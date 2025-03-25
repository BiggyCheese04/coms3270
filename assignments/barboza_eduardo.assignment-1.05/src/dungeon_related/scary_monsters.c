#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <math.h>
#include "dungeon.h"
#include "../utils_and_features/minHeap.h"
#include "../utils_and_features/pathfinding.h"

// Bit assignments for monster characteristics:
// 0x1 - Intelligence, 0x2 - Telepathy, 0x4 - Tunneling, 0x8 - Erratic

/* HELPER: Determine correct terrain for a cell at (x, y)
   This function uses the dungeon's room information to decide whether a cell should be a floor ('.') or a corridor ('#'),
   unless the underlying cell is already a stair ('<' or '>'). */
char resolve_terrain(Dungeon *d, int x, int y, char stored) {
    if (stored == '#' || stored == '<' || stored == '>')
        return stored;
    // Check if the cell is part of any room. Rooms are assumed to have floor ('.').
    for (int i = 0; i < d->num_rooms; i++) {
        Room *r = &d->rooms[i];
        if (x >= r->x && x < r->x + r->width &&
            y >= r->y && y < r->y + r->height)
            return '.';
    }
    // Otherwise, treat as corridor.
    return '#';
}

/* HELPER: Check for and resolve collisions at (x,y).
   If a monster is found at the given coordinates, it is marked dead and its cell is restored
   using resolve_terrain(). The 'exclude' parameter allows you to skip one monster (e.g. the moving one).
   Returns true if any monster was removed. */
bool check_and_resolve_collision(Dungeon *d, int x, int y, Monster *exclude) {
    bool collision = false;
    for (int i = 0; i < d->num_monsters; i++) {
        Monster *m = &d->monsters[i];
        if (m == exclude) continue;
        if (m->is_alive && m->x == x && m->y == y) {
            m->is_alive = false;
            d->dungeon[m->y][m->x].value = resolve_terrain(d, m->x, m->y, m->prev_char);
            collision = true;
        }
    }
    return collision;
}

/* MONSTER PLACEMENT */
void place_monsters(Dungeon *d, int monster_count) {
    if (!d || d->current_room_count == 0) {
        fprintf(stderr, "Invalid dungeon in place_monsters\n");
        exit(1);
    }

    d->num_monsters = monster_count;
    d->monsters = malloc(monster_count * sizeof(Monster));
    
    for (int i = 0; i < monster_count; i++) {
        int room_idx = rand() % d->current_room_count;
        Room *room = &d->rooms[room_idx];
        Monster *m = &d->monsters[i];
        
        // Try to find a valid position within the room, with a safety limit.
        int attempts = 0;
        do {
            m->x = room->x + 1 + rand() % (room->width - 2);
            m->y = room->y + 1 + rand() % (room->height - 2);
            attempts++;
            if (attempts > 1000) {
                break;  // Give up after many attempts
            }
        } while(d->dungeon[m->y][m->x].hardness != 0);
        
        // If the room cell is still impassable, search the entire dungeon.
        if(d->dungeon[m->y][m->x].hardness != 0) {
            for (int y = 1; y < BOARD_HEIGHT - 1; y++) {
                for (int x = 1; x < BOARD_WIDTH - 1; x++) {
                    if(d->dungeon[y][x].hardness == 0) {
                        m->x = x;
                        m->y = y;
                        goto placement_found;
                    }
                }
            }
        }
    placement_found:
        // Assign monster fields.
        m->speed = MONSTER_SPEED_MIN + rand() % (MONSTER_SPEED_MAX - MONSTER_SPEED_MIN + 1);
        m->is_alive = true;
        m->monster_bits = (uint8_t)(rand() % 16);
        m->type = "0123456789abcdef"[m->monster_bits];
        // Save the underlying cell value (could be floor, corridor, or stairs).
        m->prev_char = d->dungeon[m->y][m->x].value;
        // Place the monster on the board.
        d->dungeon[m->y][m->x].value = m->type;
        m->last_seen_pc_x = d->player.x;
        m->last_seen_pc_y = d->player.y;
    }
}

/* EVENT QUEUE MANAGEMENT */
void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player) {
    int speed = is_player ? ((Player*)actor)->speed : ((Monster*)actor)->speed;
    speed = speed < 1 ? 1 : speed;  // Ensure minimum speed
    
    Event *e = malloc(sizeof(Event));
    e->time = current_time + (1000 / speed);
    e->type = is_player ? ACTOR_PLAYER : ACTOR_MONSTER;
    
    if (is_player) {
        e->actor.player = (Player*)actor;
    } else {
        e->actor.monster = (Monster*)actor;
    }
    insert(event_queue, e);
}

/* LINE OF SIGHT CHECK */
// Bresenham's line algorithm from wikipedia.
bool has_line_of_sight(Dungeon *d, int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1; 
    int err = dx + dy;
    
    while (x1 != x2 || y1 != y2) {
        if (d->dungeon[y1][x1].hardness != 0) return false;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x1 += sx; }
        if (e2 <= dx) { err += dx; y1 += sy; }
    }
    return true;
}

/* MONSTER MOVEMENT LOGIC */
void move_monster(Dungeon *d, Monster *m) {
    if (!m->is_alive) return;

    int pc_x = d->player.x;
    int pc_y = d->player.y;
    int new_x = m->x, new_y = m->y;
    bool moved = false;

    // Erratic behavior: 50% chance for random move.
    if ((m->monster_bits & 0x8) && (rand() % 2 == 0)) {
        do {
            new_x = m->x + (rand() % 3 - 1);
            new_y = m->y + (rand() % 3 - 1);
        } while (new_x == m->x && new_y == m->y);
    } else {
        // Determine target.
        int target_x = pc_x, target_y = pc_y;
        bool los = (m->monster_bits & 0x2) || has_line_of_sight(d, m->x, m->y, pc_x, pc_y);
        if (!los) {
            target_x = m->last_seen_pc_x;
            target_y = m->last_seen_pc_y;
        }
        // Intelligent movement.
        if (m->monster_bits & 0x1) {
            extern int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
            extern int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
            int (*dist_map)[BOARD_WIDTH] = (m->monster_bits & 0x4) ? tunnel_map : non_tunnel_map;
            int best = INT_MAX;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    int nx = m->x + dx;
                    int ny = m->y + dy;
                    if (nx < 0 || nx >= BOARD_WIDTH || ny < 0 || ny >= BOARD_HEIGHT)
                        continue;
                    if (dist_map[ny][nx] < best) {
                        best = dist_map[ny][nx];
                        new_x = nx;
                        new_y = ny;
                    }
                }
            }
        } else { // Dumb movement.
            int dx = (target_x > m->x) ? 1 : (target_x < m->x) ? -1 : 0;
            int dy = (target_y > m->y) ? 1 : (target_y < m->y) ? -1 : 0;
            new_x = m->x + dx;
            new_y = m->y + dy;
        }
    }

    // Validate and execute move.
    if (new_x >= 0 && new_x < BOARD_WIDTH && new_y >= 0 && new_y < BOARD_HEIGHT) {
        Cell *target_cell = &d->dungeon[new_y][new_x];
        bool can_move = false;
        
        // Tunneling handling.
        if (target_cell->hardness > 0) {
            if (m->monster_bits & 0x4) { // Tunneling allowed.
                target_cell->hardness = (target_cell->hardness >= 85) ? target_cell->hardness - 85 : 0;
                if (target_cell->hardness == 0) {
                    target_cell->value = '#';
                    run_pathfinding_methods(d);
                    can_move = true;
                }
            }
        } else {
            can_move = true;
        }

        if (can_move) {
            // Collision with PC.
            if (new_x == pc_x && new_y == pc_y) {
                d->player.is_alive = false;
            }
            // Resolve monster vs. monster collisions (excluding the moving monster).
            check_and_resolve_collision(d, new_x, new_y, m);
            
            // Update current monster's position.
            d->dungeon[m->y][m->x].value = resolve_terrain(d, m->x, m->y, m->prev_char);
            m->prev_char = target_cell->value;
            m->x = new_x;
            m->y = new_y;
            target_cell->value = m->type;
            moved = true;
        }
    }

    // Update last seen PC position if moved and LOS exists.
    if (moved && has_line_of_sight(d, m->x, m->y, pc_x, pc_y)) {
        m->last_seen_pc_x = pc_x;
        m->last_seen_pc_y = pc_y;
    }
}

/* RANDOM PLAYER MOVEMENT LOGIC */
void random_pc_movement(Dungeon *d) {
    int dx = rand() % 3 - 1;
    int dy = rand() % 3 - 1;
    int new_x = d->player.x + dx;
    int new_y = d->player.y + dy;

    if (new_x >= 0 && new_x < BOARD_WIDTH &&
        new_y >= 0 && new_y < BOARD_HEIGHT &&
        d->dungeon[new_y][new_x].hardness == 0) {

        bool in_room = false;
        for (int i = 0; i < d->num_rooms; i++) {
            Room *r = &d->rooms[i];
            if (new_x >= r->x && new_x < r->x + r->width &&
                new_y >= r->y && new_y < r->y + r->height) {
                in_room = true;
                break;
            }
        }

        if (in_room) {
            // Use collision helper to remove any monster at the new location.
            check_and_resolve_collision(d, new_x, new_y, NULL);
            d->dungeon[d->player.y][d->player.x].value = '.';  // Restore floor.
            d->player.x = new_x;
            d->player.y = new_y;
            d->dungeon[new_y][new_x].value = '@';
        }
    }
}

/* GAME STATUS CHECK */
void check_game_status(Dungeon *d) {
    for (int i = 0; i < d->num_monsters; i++) {
        Monster *m = &d->monsters[i];
        if (m->is_alive && m->x == d->player.x && m->y == d->player.y) {
            d->player.is_alive = false;
            return;
        }
    }
}

/* HELPER: COUNT ALIVE MONSTERS */
int count_alive_monsters(Dungeon *d) {
    int count = 0;
    for (int i = 0; i < d->num_monsters; i++) {
        if (d->monsters[i].is_alive)
            count++;
    }
    return count;
}
