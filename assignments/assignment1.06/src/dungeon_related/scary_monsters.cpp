#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <cstdint>
#include <cmath>
#include "dungeon.h"
#include "../utils_and_features/minHeap.h"
#include "../utils_and_features/pathfinding.h"

// Helper: determine correct terrain for a cell.
char resolve_terrain(Dungeon *d, int x, int y, char stored) {
    if (stored == '#' || stored == '<' || stored == '>' || stored == ' ')
        return stored;

    // otherwise check if it's a room
    for (int i = 0; i < d->num_rooms; i++) {
        Room *r = &d->rooms[i];
        if (x >= r->x && x < r->x + r->width &&
            y >= r->y && y < r->y + r->height)
            return '.';
    }
    return '#';
}

// Helper: check and resolve collisions.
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

// Monster placement function.
void place_monsters(Dungeon *d, int monster_count) {
    if (!d || d->current_room_count == 0) {
        fprintf(stderr, "Invalid dungeon in place_monsters\n");
        exit(1);
    }
    d->num_monsters = monster_count;
    d->monsters = (Monster*)malloc(monster_count * sizeof(Monster));
    for (int i = 0; i < monster_count; i++) {
        int room_idx = rand() % d->current_room_count;
        Room *room = &d->rooms[room_idx];
        Monster *m = &d->monsters[i];
        int attempts = 0;
        do {
            m->x = room->x + 1 + rand() % (room->width - 2);
            m->y = room->y + 1 + rand() % (room->height - 2);
            attempts++;
            if (attempts > 1000) break;
        } while(d->dungeon[m->y][m->x].hardness != 0);
        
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
        m->speed = MONSTER_SPEED_MIN + rand() % (MONSTER_SPEED_MAX - MONSTER_SPEED_MIN + 1);
        m->is_alive = true;
        m->monster_bits = (uint8_t)(rand() % 16);
        const char *bits = "0123456789abcdef";
        m->type = bits[m->monster_bits];
        m->prev_char = d->dungeon[m->y][m->x].value;
        d->dungeon[m->y][m->x].value = m->type;
        m->last_seen_pc_x = d->player.x;
        m->last_seen_pc_y = d->player.y;
    }
}

// Event scheduling helper.
void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player) {
    int speed = is_player ? ((Player*)actor)->speed : ((Monster*)actor)->speed;
    speed = speed < 1 ? 1 : speed;
    Event *e = (Event*)malloc(sizeof(Event));
    e->time = current_time + (1000 / speed);
    e->type = is_player ? ACTOR_PLAYER : ACTOR_MONSTER;
    if (is_player)
        e->actor.player = (Player*)actor;
    else
        e->actor.monster = (Monster*)actor;
    insert(event_queue, e);
}

// Bresenham's line algorithm for line-of-sight.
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

// Monster movement logic.
void move_monster(Dungeon *d, Monster *m) {
    if (!m->is_alive) return;
    int pc_x = d->player.x;
    int pc_y = d->player.y;
    int new_x = m->x, new_y = m->y;
    bool moved = false;
    if ((m->monster_bits & 0x8) && (rand() % 2 == 0)) {
        do {
            new_x = m->x + (rand() % 3 - 1);
            new_y = m->y + (rand() % 3 - 1);
        } while (new_x == m->x && new_y == m->y);
    } else {
        int target_x = pc_x, target_y = pc_y;
        bool los = (m->monster_bits & 0x2) || has_line_of_sight(d, m->x, m->y, pc_x, pc_y);
        if (!los) {
            target_x = m->last_seen_pc_x;
            target_y = m->last_seen_pc_y;
        }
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
        } else {
            int dx = (target_x > m->x) ? 1 : (target_x < m->x) ? -1 : 0;
            int dy = (target_y > m->y) ? 1 : (target_y < m->y) ? -1 : 0;
            new_x = m->x + dx;
            new_y = m->y + dy;
        }
    }
    if (new_x >= 0 && new_x < BOARD_WIDTH && new_y >= 0 && new_y < BOARD_HEIGHT) {
        Cell *target_cell = &d->dungeon[new_y][new_x];
        bool can_move = false;
        if (target_cell->hardness > 0) {
            if (m->monster_bits & 0x4) {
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
            if (new_x == pc_x && new_y == pc_y)
                d->player.is_alive = false;
            check_and_resolve_collision(d, new_x, new_y, m);
            d->dungeon[m->y][m->x].value = resolve_terrain(d, m->x, m->y, m->prev_char);
            m->prev_char = target_cell->value;
            m->x = new_x;
            m->y = new_y;
            target_cell->value = m->type;
            moved = true;
        }
    }
    if (moved && has_line_of_sight(d, m->x, m->y, pc_x, pc_y)) {
        m->last_seen_pc_x = pc_x;
        m->last_seen_pc_y = pc_y;
    }
}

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
            check_and_resolve_collision(d, new_x, new_y, nullptr);
            d->dungeon[d->player.y][d->player.x].value = '.';
            d->player.x = new_x;
            d->player.y = new_y;
            d->dungeon[new_y][new_x].value = '@';
        }
    }
}

void check_game_status(Dungeon *d) {
    for (int i = 0; i < d->num_monsters; i++) {
        Monster *m = &d->monsters[i];
        if (m->is_alive && m->x == d->player.x && m->y == d->player.y) {
            d->player.is_alive = false;
            return;
        }
    }
}

int count_alive_monsters(Dungeon *d) {
    int count = 0;
    for (int i = 0; i < d->num_monsters; i++) {
        if (d->monsters[i].is_alive)
            count++;
    }
    return count;
}
