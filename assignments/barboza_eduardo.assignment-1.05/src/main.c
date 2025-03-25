#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "dungeon_related/dungeon.h"
#include "utils_and_features/pathfinding.h"
#include "utils_and_features/minHeap.h"
#include "user_interface_stuff/ui.h"
#include "user_interface_stuff/input.h"
#include "user_interface_stuff/movement.h"

/**
 * Main entry point for our game. 
 * Handles saving and loading of dungeons (when specified), as well as generating new dungeons.
 * Also runs pathfinding algorithms for both tunneling and non-tunneling monsters.
 */
int main(int argc, char *argv[]) {
    Dungeon d = {0};
    int save = 0;
    int load = 0;
    int num_monsters = 10;
    MinHeap *event_queue = NULL;
    d.level = 1;            // Initialize dungeon level to 1

    // Check command-line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save") == 0) {
            save = 1;
        } else if (strcmp(argv[i], "--load") == 0) {
            load = 1;
        } else if (strcmp(argv[i], "--nummon") == 0) {
            if (i + 1 < argc) {
                num_monsters = atoi(argv[i + 1]);
                num_monsters = (num_monsters < 1) ? 10 : num_monsters;
                i++;
            }
        }
    }

    init_ui();  // Initialize ncurses

    // Initialize dungeon (load if requested, else generate new dungeon)
    if (load) {
        if (load_dungeon(&d) != 0) {
            mvprintw(0, 0, "Failed to load dungeon; generating a new dungeon...\n");
            refresh();
            napms(1000);
            srand(time(NULL));
            generate_dungeon(&d, true);
        } else {
            srand(time(NULL));
        }
    } else {
        srand(time(NULL));
        generate_dungeon(&d, true);
    }

    // Initialize player
    d.player.speed = PC_SPEED;
    d.player.is_alive = true;

    // Setup monsters and initial pathfinding
    place_monsters(&d, num_monsters);
    run_pathfinding_methods(&d);

    // Save dungeon if requested
    if (save) {
        if (save_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to save dungeon.\n");
        }
    }

    // Create event queue
    event_queue = create_min_heap(1000, event_compare);
    schedule_next_event(event_queue, &d.player, 0, 1);
    for (int i = 0; i < d.num_monsters; i++) {
        schedule_next_event(event_queue, &d.monsters[i], 0, 0);
    }

    // Main game loop
    int ch;
    bool in_monster_list = false;
    int monster_list_offset = 0;
    while (!is_empty(event_queue) && d.player.is_alive && count_alive_monsters(&d) > 0) {
        if (in_monster_list) {
            draw_game(&d, true, monster_list_offset);
            ch = getch();
            switch(ch) {
                case KEY_UP:
                    if (monster_list_offset > 0)
                        monster_list_offset--;
                    break;
                case KEY_DOWN: {
                    int max_lines = ((LINES - 6) - 3 + 1);
                    if (monster_list_offset < d.num_monsters - max_lines)
                        monster_list_offset++;
                    break;
                }
                case 'm':
                case 27:
                    in_monster_list = false;
                    flushinp();
                    break;
                case 'Q':
                    cleanup_ui();
                    goto game_cleanup;
                default:
                    break;
            }
            continue;
        }
        
        Event *e = extract_min(event_queue);
        if (e->type == ACTOR_PLAYER) {
            draw_game(&d, false, 0);
            ch = getch();

            Action action = handle_input(ch);

            //if input not defined, do nothing but schedule next event
            if (action == NO_ACTION) {
                
                Event *new_event = malloc(sizeof(Event));
                new_event->time = e->time;
                new_event->type = ACTOR_PLAYER;
                new_event->actor.player = &d.player;
                insert(event_queue, new_event);
                free(e);
                continue;
            }
            if (action == TOGGLE_MONSTER_LIST) {
                in_monster_list = true;
                monster_list_offset = 0;
                flushinp();
                insert(event_queue, e);
                continue;
            }
            if (action == STAIRS_DOWN || action == STAIRS_UP) {
                int direction = (action == STAIRS_DOWN) ? -1 : 1;
                int old_level = d.level;
                handle_stairs(&d, direction);
                if (d.level != old_level) {
                    destroy_min_heap(event_queue);
                    event_queue = create_min_heap(1000, event_compare);
                    schedule_next_event(event_queue, &d.player, 0, 1);
                    for (int i = 0; i < d.num_monsters; i++) {
                        schedule_next_event(event_queue, &d.monsters[i], 0, 0);
                    }
                    run_pathfinding_methods(&d);
                    free(e);
                    continue;
                }
            } else {
                switch(action) {
                    case MOVE_NW: move_pc(&d, -1, -1); break;
                    case MOVE_N:  move_pc(&d, 0, -1); break;
                    case MOVE_NE: move_pc(&d, 1, -1); break;
                    case MOVE_W:  move_pc(&d, -1, 0); break;
                    case MOVE_E:  move_pc(&d, 1, 0); break;
                    case MOVE_SW: move_pc(&d, -1, 1); break;
                    case MOVE_S:  move_pc(&d, 0, 1); break;
                    case MOVE_SE: move_pc(&d, 1, 1); break;
                    case QUIT_GAME:
                        cleanup_ui();
                        goto game_cleanup;
                    default: break;
                }
                if (action != NO_ACTION)
                    run_pathfinding_methods(&d);
            }
        } else {
            move_monster(&d, e->actor.monster);
        }
        
        if (e->type == ACTOR_PLAYER) {
            schedule_next_event(event_queue, e->actor.player, e->time, 1);
        } else {
            schedule_next_event(event_queue, e->actor.monster, e->time, 0);
        }
        
        check_game_status(&d);
        free(e);
    }
    
    // Show game over screen
    if (!d.player.is_alive) {
        draw_game_over(false, &d);
    } else {
        draw_game_over(true, &d);
    }
    
game_cleanup:
    cleanup_ui();
    destroy_min_heap(event_queue);
    destroy_dungeon(&d);
    
    return 0;
}
