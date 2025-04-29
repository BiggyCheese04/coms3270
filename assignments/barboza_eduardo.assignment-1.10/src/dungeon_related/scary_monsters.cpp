#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <ctime>
#include <unordered_set>
#include <algorithm>
#include "dungeon.h"
#include "../utils_and_features/minHeap.h"
#include "../utils_and_features/pathfinding.h"
#include "../parsing/monster_parsing.h"
#include "combat.h"

// Bit assignments for monster characteristics:
// 0x1 - Intelligence, 0x2 - Telepathy, 0x4 - Tunneling, 0x8 - Erratic

/* HELPER: Determine correct terrain for a cell at (x, y)
   This function uses the dungeon's room information to decide whether a cell should be a floor ('.') or a corridor ('#'),
   unless the underlying cell is already a stair ('<' or '>'). */

static std::unordered_set<std::string> killedUniqueMonsters; // Set to track killed unique monsters


/*
HANDLES NPC-TO-NPC COLLISIONS
- 
*/
static bool is_passable_and_empty(Dungeon *d, int x, int y) {
    if (x < 0 || x >= BOARD_WIDTH || y < 0 || y >= BOARD_HEIGHT) {
        return false;
    }
    if (d->dungeon[y][x].hardness != 0) {
        return false;
    }
    // no PC
    if (d->player.x == x && d->player.y == y) {
        return false;
    }
    // no other monster
    for (int i = 0; i < d->num_monsters; ++i) {
        Monster &o = d->monsters[i];
        if (o.is_alive && o.x == x && o.y == y) {
            return false;
        }
    }
    return true;
}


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
    return '#'; //otherwise treat as corridor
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
            // NEW: record unique kill
            if (m->unique) {
                killedUniqueMonsters.insert(m->name);
            }
            d->dungeon[m->y][m->x].value = resolve_terrain(d, m->x, m->y, m->prev_char);
            collision = true;
        }
    }
    return collision;
}

// Place monsters using the selection criteria described in the assignment.
void place_monsters(Dungeon *d, int monster_count) {
    if (!d || d->current_room_count == 0) {
        fprintf(stderr, "Invalid dungeon in place_monsters\n");
        exit(1);
    }
    
    const char *home = getenv("HOME");
    if (!home) {
        fprintf(stderr, "HOME environment variable not set\n");
        exit(1);
    }
    std::string monsterFilePath = std::string(home) + "/.rlg327/monster_desc.txt";
    std::vector<MonsterDescription> monsterDescs = parse_monster_descriptions(monsterFilePath);
    if (monsterDescs.empty()) {
        fprintf(stderr, "No monster descriptions available.\n");
        exit(1);
    }
    
    d->num_monsters = monster_count;
    //d->monsters = (Monster*)malloc(monster_count * sizeof(Monster));

    // Allocate memory for monsters dynamically.
    d->monsters = new Monster[monster_count];

    if (!d->monsters) {
        perror("Failed to allocate memory for monsters");
        exit(1);
    }
    
    // Keep track of unique monsters already generated.
    std::unordered_set<std::string> uniqueMonstersGenerated;
    
    for (int i = 0; i < monster_count; i++) {
        bool placed = false;
        int attempts = 0;
        while (!placed && attempts < 1000) {
            attempts++;
            int idx = rand() % monsterDescs.size();
            MonsterDescription candidate = monsterDescs[idx];

            // NEW: skip killed unique
            if (std::find(candidate.abilities.begin(), candidate.abilities.end(), "UNIQ")
                != candidate.abilities.end() &&
                killedUniqueMonsters.count(candidate.name)) {
                continue; // Skip if the monster is unique and has been killed. 
            }

            int roll = rand() % 100;
            if (roll >= candidate.rarity)
                continue;
            
            // Check for uniqueness: if candidate has "UNIQ" in its abilities.
            bool isUnique = false;
            for (auto &abil : candidate.abilities) {
                if (abil == "UNIQ") {
                    isUnique = true;
                    break;
                }
            }
            if (isUnique && (uniqueMonstersGenerated.find(candidate.name) != uniqueMonstersGenerated.end()))
                continue;
            
            // Generate a new monster instance via the factory method.
            Monster *m_ptr = candidate.generateInstance();
            if (!m_ptr)
                continue;
            
            // Find the PC’s room index
            int pc_room_idx = 0;
            for (int i = 0; i < d->current_room_count; i++) {
            Room &r = d->rooms[i];
            if (d->player.x >= r.x && d->player.x <  r.x + r.width &&
                d->player.y >= r.y && d->player.y <  r.y + r.height) {
                    
                pc_room_idx = i;
                break;

                }
            }

            // Pick a random room that isn’t the PC’s
            int room_idx;
            do {
            room_idx = rand() % d->current_room_count;
            } while (room_idx == pc_room_idx);

            Room *room = &d->rooms[room_idx];
            int pos_attempts = 0;
            while (pos_attempts < 1000) {
                pos_attempts++;
                m_ptr->x = room->x + 1 + rand() % (room->width - 2);
                m_ptr->y = room->y + 1 + rand() % (room->height - 2);
                if (d->dungeon[m_ptr->y][m_ptr->x].hardness == 0) {
                    if (m_ptr->x == d->player.x && m_ptr->y == d->player.y) {
                        continue; // Skip if the monster is placed on the player
                    }
                    break;
                }
            }
            if (pos_attempts >= 1000) {
                free(m_ptr);
                continue;
            }
            
            m_ptr->prev_char = d->dungeon[m_ptr->y][m_ptr->x].value;
            d->dungeon[m_ptr->y][m_ptr->x].value = m_ptr->type;
            d->monsters[i] = *m_ptr;  // Copy the generated monster instance.
            delete m_ptr;
            
            if (isUnique)
                uniqueMonstersGenerated.insert(candidate.name);
            placed = true;
        }
        if (!placed) {
            fprintf(stderr, "Warning: Could only place %d monsters.\n", i);
            d->num_monsters = i;
            break;
        }
    }
}

/* MONSTER PLACEMENT */
/*
void place_monsters(Dungeon *d, int monster_count) {
    if (!d || d->current_room_count == 0) {
        fprintf(stderr, "Invalid dungeon in place_monsters\n");
        exit(1);
    }

    // Ensure monster_count is within reasonable limits
    d->num_monsters = monster_count;
    d->monsters = (Monster*)malloc(monster_count * sizeof(Monster));

    for (int i = 0; i < monster_count; i++) {
        int room_idx = rand() % d->current_room_count;
        Room *room = &d->rooms[room_idx];
        Monster *m = &d->monsters[i];

        //try to place the monster in a random position within the room
        int attempts = 0;
        do {
            m->x = room->x + 1 + rand() % (room->width - 2);
            m->y = room->y + 1 + rand() % (room->height - 2);
            attempts++;
            if (attempts > 1000) break; // Give up after many attempts to avoid infinite loop
        } while(d->dungeon[m->y][m->x].hardness != 0);
        
        // If the room cell is still impassable after many attempts, search the entire dungeon.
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
        //assign monster attributes
        m->speed = MONSTER_SPEED_MIN + rand() % (MONSTER_SPEED_MAX - MONSTER_SPEED_MIN + 1);
        m->is_alive = true;
        m->monster_bits = (uint8_t)(rand() % 16);
        const char *bits = "0123456789abcdef";
        m->type = bits[m->monster_bits];

        //save the underlying cell value (could be floor, corridor, or stairs)
        m->prev_char = d->dungeon[m->y][m->x].value;

        //place monster in the dungeon
        d->dungeon[m->y][m->x].value = m->type;
        m->last_seen_pc_x = d->player.x;
        m->last_seen_pc_y = d->player.y;
    }
}
*/

// Event scheduling helper.
void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player) {
    int speed = is_player ? ((Player*)actor)->speed : ((Monster*)actor)->speed;
    speed = speed < 1 ? 1 : speed;  // Ensure minimum speed

    Event *e = (Event*)malloc(sizeof(Event));
    e->time = current_time + (1000 / speed);
    e->type = is_player ? ACTOR_PLAYER : ACTOR_MONSTER;

    if (is_player)
        e->actor.player = (Player*)actor;
    else
        e->actor.monster = (Monster*)actor;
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

    //erratic behavior: 50% chance to move randomly
    if ((m->monster_bits & 0x8) && (rand() % 2 == 0)) {
        do {
            new_x = m->x + (rand() % 3 - 1);
            new_y = m->y + (rand() % 3 - 1);
        } while (new_x == m->x && new_y == m->y);
    } else {
        //determine target
        int target_x = pc_x, target_y = pc_y;
        bool los = (m->monster_bits & 0x2) || has_line_of_sight(d, m->x, m->y, pc_x, pc_y);
        if (!los) {
            target_x = m->last_seen_pc_x;
            target_y = m->last_seen_pc_y;
        }
        //intelligent monsters (0x1) will try to move towards the player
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
        } else {    //dumb monsters (not intelligent)
            int dx = (target_x > m->x) ? 1 : (target_x < m->x) ? -1 : 0;
            int dy = (target_y > m->y) ? 1 : (target_y < m->y) ? -1 : 0;
            new_x = m->x + dx;
            new_y = m->y + dy;
        }
    }

    //validate and execute the move
    if (new_x >= 0 && new_x < BOARD_WIDTH && new_y >= 0 && new_y < BOARD_HEIGHT) {
        Cell *target_cell = &d->dungeon[new_y][new_x];
        bool can_move = false;

        //tunneling handling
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
            // 1) Attack PC if moving into them
            if (new_x == pc_x && new_y == pc_y) {
                monster_attack(d, m);
                return;
            }
        
            // 2) If another monster is here, displace it
            Monster *other = nullptr;
            for (int i = 0; i < d->num_monsters; ++i) {
                Monster &cand = d->monsters[i];
                if (&cand != m && cand.is_alive &&
                    cand.x == new_x && cand.y == new_y) {
                    other = &cand;
                    break;
                }
            }
            if (other) {
                int ox = other->x, oy = other->y;
                int dest_x = m->x, dest_y = m->y;  // default: swap into this monster's spot
                bool displaced = false;
        
                // Look for any free neighbor around the occupant
                for (int dy = -1; dy <= 1 && !displaced; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx == 0 && dy == 0) {
                            continue;
                        }
                        int nx = ox + dx, ny = oy + dy;
                        if (is_passable_and_empty(d, nx, ny)) {
                            dest_x = nx; dest_y = ny;
                            displaced = true;
                            break;
                        }
                    }
                }
        
                // Restore the occupant’s old cell
                d->dungeon[oy][ox].value =
                    resolve_terrain(d, ox, oy, other->prev_char);
        
                // Move the occupant
                char saved_under = d->dungeon[dest_y][dest_x].value;
                other->prev_char = saved_under;
                other->x = dest_x;
                other->y = dest_y;
                d->dungeon[dest_y][dest_x].value = other->type;
            }
        
            // 3) Now move *this* monster into the vacated spot
            d->dungeon[m->y][m->x].value =
                resolve_terrain(d, m->x, m->y, m->prev_char);
            m->prev_char = d->dungeon[new_y][new_x].value;
            m->x = new_x; m->y = new_y;
            target_cell->value = m->type;
            moved = true;
        }
    }

    //update last seen PC position if moved and line of sight exists
    if (moved && has_line_of_sight(d, m->x, m->y, pc_x, pc_y)) {
        m->last_seen_pc_x = pc_x;
        m->last_seen_pc_y = pc_y;
    }
}

/* 
RANDOM PLAYER MOVEMENT LOGIC 
- old code here JIC; not used currently
*/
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

/* 
GAME STATUS CHECK 
check if this move caused the player to die.
*/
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
