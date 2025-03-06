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
        
        // Find valid position within room
        do {
            m->x = room->x + 1 + rand() % (room->width - 2);
            m->y = room->y + 1 + rand() % (room->height - 2);
        } while(d->dungeon[m->y][m->x].hardness != 0);

        // assign monster fields
        m->speed = MONSTER_SPEED_MIN + rand() % (MONSTER_SPEED_MAX - MONSTER_SPEED_MIN + 1);
        m->is_alive = true;
        m->monster_bits = (uint8_t)(rand() % 16);  //explicit cast to uint8_t JIC lmao
        m->type = "0123456789abcdef"[m->monster_bits];
        m->prev_char = d->dungeon[m->y][m->x].value;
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
    e->time = current_time + (1000 / speed); // Integer division as per spec
    e->type = is_player ? ACTOR_PLAYER : ACTOR_MONSTER;
    
    if (is_player) {
        e->actor.player = (Player*)actor;
    } else {
        e->actor.monster = (Monster*)actor;
    }
    insert(event_queue, e);
}

/* LINE OF SIGHT CHECK */
// Bresenham's line algorithm from the wikipedia page
// https://en.wikipedia.org/wiki/Bresenham%27s_line_algorithm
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

    // Erratic behavior: 50% chance for random move
    //bitwise operations should work identially gor uint8_t and int!
    //plus we already explicitly cast to a uint8_t when assigning monster_bits
    if ((m->monster_bits & 0x8) && (rand() % 2 == 0)) {
        do { // Ensure we get a new position
            new_x = m->x + (rand() % 3 - 1);
            new_y = m->y + (rand() % 3 - 1);
        } while (new_x == m->x && new_y == m->y);
    } else {
        // Target determination
        int target_x = pc_x, target_y = pc_y;
        bool has_los = (m->monster_bits & 0x2) || has_line_of_sight(d, m->x, m->y, pc_x, pc_y);
        
        if (!has_los) {
            target_x = m->last_seen_pc_x;
            target_y = m->last_seen_pc_y;
        }

        // Intelligent pathfinding
        if (m->monster_bits & 0x1) {
            extern int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
            extern int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
            int (*dist_map)[BOARD_WIDTH] = (m->monster_bits & 0x4) ? tunnel_map : non_tunnel_map;
            
            int best = INT_MAX;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    int nx = m->x + dx;
                    int ny = m->y + dy;
                    if (nx < 0 || nx >= BOARD_WIDTH || ny < 0 || ny >= BOARD_HEIGHT) continue;
                    
                    if (dist_map[ny][nx] < best) {
                        best = dist_map[ny][nx];
                        new_x = nx;
                        new_y = ny;
                    }
                }
            }
        } else { // Dumb, silly movement
            int dx = (target_x > m->x) ? 1 : (target_x < m->x) ? -1 : 0;
            int dy = (target_y > m->y) ? 1 : (target_y < m->y) ? -1 : 0;
            new_x = m->x + dx;
            new_y = m->y + dy;
        }
    }

    // Validate and execute move
    if (new_x >= 0 && new_x < BOARD_WIDTH && new_y >= 0 && new_y < BOARD_HEIGHT) {
        Cell *target_cell = &d->dungeon[new_y][new_x];
        bool can_move = false;

        // Tunneling handling
        if (target_cell->hardness > 0) {
            if (m->monster_bits & 0x4) { // Tunneling allowed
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
            // handles collisions
            if (new_x == pc_x && new_y == pc_y) {
                d->player.is_alive = false;
            }

            // monster vs monster collisions
            for (int i = 0; i < d->num_monsters; i++) {
                Monster *other = &d->monsters[i];
                if (other != m && other->is_alive && other->x == new_x && other->y == new_y) {
                    other->is_alive = false;
                    d->num_monsters--;
                }
            }

            // update position
            d->dungeon[m->y][m->x].value = m->prev_char;
            m->prev_char = target_cell->value;
            m->x = new_x;
            m->y = new_y;
            target_cell->value = m->type;
            moved = true;
        }
    }

    // update last known position
    if (moved && has_line_of_sight(d, m->x, m->y, pc_x, pc_y)) {
        m->last_seen_pc_x = pc_x;
        m->last_seen_pc_y = pc_y;
    }
}

/* PLAYER MOVEMENT LOGIC */
void random_pc_movement(Dungeon *d) {
    int dx = rand() % 3 - 1;
    int dy = rand() % 3 - 1;
    int new_x = d->player.x + dx;
    int new_y = d->player.y + dy;

    if (new_x >= 0 && new_x < BOARD_WIDTH &&
        new_y >= 0 && new_y < BOARD_HEIGHT &&
        d->dungeon[new_y][new_x].hardness == 0) {  // Only move in passable cells

        // Check if new position is in any room
        bool in_room = false;
        for(int i = 0; i < d->num_rooms; i++) {
            Room *r = &d->rooms[i];
            if(new_x >= r->x && new_x < r->x + r->width &&
               new_y >= r->y && new_y < r->y + r->height) {
                in_room = true;
                break;
            }
        }

        if(in_room) {
            // Check for monster collisions
            for(int i = 0; i < d->num_monsters; i++) {
                Monster *m = &d->monsters[i];
                if(m->is_alive && m->x == new_x && m->y == new_y) {
                    m->is_alive = false;
                    d->num_monsters--;
                }
            }

            // Update PC position (no prev_char needed)
            d->dungeon[d->player.y][d->player.x].value = '.';  // Restore floor
            d->player.x = new_x;
            d->player.y = new_y;
            d->dungeon[new_y][new_x].value = '@';
        }
    }
}

/* GAME STATUS CHECK */
void check_game_status(Dungeon *d) {
    // Redundant safety check
    for (int i = 0; i < d->num_monsters; i++) {
        Monster *m = &d->monsters[i];
        if (m->is_alive && m->x == d->player.x && m->y == d->player.y) {
            d->player.is_alive = false;
            return;
        }
    }
}