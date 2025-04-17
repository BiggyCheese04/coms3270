#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include "dungeon_related/dungeon.h"
#include "utils_and_features/pathfinding.h"
#include "utils_and_features/minHeap.h"
#include "user_interface_stuff/ui.h"
#include "user_interface_stuff/input.h"
#include "user_interface_stuff/movement.h"
#include "utils_and_features/globals.h"
#include "parsing/monster_parsing.h"
#include "parsing/item_parsing.h"

/**
 * Main entry point for our game.
 * Handles saving and loading of dungeons (when specified), as well as generating new dungeons.
 * Also runs pathfinding algorithms for both tunneling and non-tunneling monsters.
 */
int main(int argc, char *argv[])
{
    Dungeon d;

    // switches
    int save = 0;
    int load = 0;
    bool parseMonsters = false;
    bool parseItems = false;

    int num_monsters = 10;
    MinHeap *event_queue = nullptr;
    d.level = 1;

    // Process command-line arguments.
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--save") == 0)
            save = 1;
        else if (strcmp(argv[i], "--load") == 0)
            load = 1;
        else if (strcmp(argv[i], "--nummon") == 0)
        {
            if (i + 1 < argc)
            {
                num_monsters = atoi(argv[i + 1]);
                num_monsters = (num_monsters < 1) ? 10 : num_monsters;
                i++;
            }
        }
        else if (strcmp(argv[i], "--parse_monsters") == 0)
        {
            parseMonsters = true;
        }
        else if (strcmp(argv[i], "--parse_items") == 0)
        {
            parseItems = true;
        }
    }

    /*
    PARSE MONSTERS
    */
    if (parseMonsters)
    {
        const char *home = getenv("HOME");
        if (!home)
        {
            fprintf(stderr, "HOME environment variable not set\n");
            return 1;
        }
        std::string monster_path = std::string(home) + "/.rlg327/monster_desc.txt";
        auto monsters = parse_monster_descriptions(monster_path);
        print_monster_descriptions(monsters);
        return 0;
    }

    /*
    PARSE ITEMS
    */
    if (parseItems)
    {
        const char *home = getenv("HOME");
        if (!home)
        {
            fprintf(stderr, "HOME environment variable not set\n");
            exit(1);
        }
        std::string item_path = std::string(home) + "/.rlg327/object_desc.txt";
        auto items = parse_item_descriptions(item_path);
        print_item_descriptions(items);
        return 0; // Exit after printing parsed item definitions.
    }

    init_ui(); // Initialize ncurses.

    // Initialize dungeon (load or generate new).
    if (load)
    {
        if (load_dungeon(&d) != 0)
        {
            mvprintw(0, 0, "Failed to load dungeon; generating a new dungeon...\n");
            refresh();
            napms(1000);
            srand(time(NULL));
            generate_dungeon(&d, true);
        }
        else
        {
            srand(time(NULL));
        }
    }
    else
    {
        srand(time(NULL));
        generate_dungeon(&d, true);
    }

    // Initialize player.
    d.player.speed = PC_SPEED;
    d.player.is_alive = true;

    // Place monsters in the dungeon.
    place_monsters(&d, num_monsters);
    place_items(&d, 10);

    //run pathfinding methods
    run_pathfinding_methods(&d);

    // Initialize event queue.
    if (save)
    {
        if (save_dungeon(&d) != 0)
            fprintf(stderr, "Failed to save dungeon.\n");
    }

    // Initialize event queue and schedule initial events.
    event_queue = create_min_heap(1000, event_compare);
    schedule_next_event(event_queue, &d.player, 0, 1);
    for (int i = 0; i < d.num_monsters; i++)
    {
        schedule_next_event(event_queue, &d.monsters[i], 0, 0);
    }

    // MAIN GAME LOOP
    int ch;
    bool in_monster_list = false;
    int monster_list_offset = 0;
    while (!is_empty(event_queue) && d.player.is_alive && count_alive_monsters(&d) > 0)
    {

        // check for monster list mode
        if (in_monster_list)
        {
            draw_game(&d, true, monster_list_offset);
            ch = getch();
            switch (ch)
            {
            case KEY_UP:
                if (monster_list_offset > 0)
                    monster_list_offset--;
                break;
            case KEY_DOWN:
            {
                int max_lines = ((LINES - 6) - 3 + 1);
                if (monster_list_offset < d.num_monsters - max_lines)
                    monster_list_offset++;
                break;
            }
            case 'm':
            case 27:
                in_monster_list = false; // exit monster list mode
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

        Event *e = (Event *)extract_min(event_queue);
        if (e->type == ACTOR_PLAYER)
        {

            // Redraw the game screen for player input
            draw_game(&d, false, 0);
            ch = getch();
            Action action = handle_input(ch);

            // handle FOG OF WAR toggling input
            if (action == FOG_TOGGLE)
            {
                fog_free_mode = !fog_free_mode; // Toggle fog of war

                // Reschedule the player event to keep the game running
                Event *new_event = (Event *)malloc(sizeof(Event));

                new_event->time = e->time;
                new_event->type = ACTOR_PLAYER;
                new_event->actor.player = &d.player;

                insert(event_queue, new_event);
                free(e);
                continue;
            }
            else if (action == TELEPORT)
            { // handle TELEPORT action input
                if (!teleport_mode)
                {
                    // enter teleport mode
                    // init target cursor to PC current position
                    teleport_mode = true;
                    teleport_target_x = d.player.x;
                    teleport_target_y = d.player.y;
                }
                else
                {
                    // Confirm teleport: move PC to target
                    int old_x = d.player.x;
                    int old_y = d.player.y;
                    char old_prev = d.player.prev_char; // Save the previous character at the old position

                    d.dungeon[old_y][old_x].value = old_prev; // Clear old position in dungeon
                    d.player.memory[old_y][old_x] = old_prev; // Clear memory for old position

                    // Clear old position
                    d.player.x = teleport_target_x;
                    d.player.y = teleport_target_y;

                    // check for character collision
                    check_and_resolve_collision(&d, teleport_target_x, teleport_target_y, nullptr);

                    d.player.prev_char = d.dungeon[d.player.y][d.player.x].value; // update previous character
                    d.dungeon[d.player.y][d.player.x].value = '@';                // set new position
                    teleport_mode = false;                                        // exit teleport mode
                }

                // reschedule the player event to keep the game running
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }
            else if (action == TELEPORT_RANDOM)
            { // RANDOM TELEPORTATION
                if (teleport_mode)
                {
                    int rx;
                    int ry;
                    // Continue picking random positions until we find one that's not immutable rock.
                    do
                    {
                        rx = (rand() % (BOARD_WIDTH - 2)) + 1;
                        ry = (rand() % (BOARD_HEIGHT - 2)) + 1;
                    } while (d.dungeon[ry][rx].hardness == 255);
                    teleport_target_x = rx;
                    teleport_target_y = ry;

                    // Move the player to the new position.
                    d.dungeon[d.player.y][d.player.x].value = d.player.prev_char; // Clear old position
                    d.player.x = teleport_target_x;
                    d.player.y = teleport_target_y;

                    check_and_resolve_collision(&d, teleport_target_x, teleport_target_y, nullptr);

                    d.player.prev_char = d.dungeon[d.player.y][d.player.x].value; // Update underlying terrain
                    d.dungeon[d.player.y][d.player.x].value = '@';                // Set new position
                    teleport_mode = false;                                        // Exit teleport mode
                }
                insert(event_queue, e); // Reinsert event to keep the game running.
                continue;
            }

            /*
            TELEPORT MODE
            update our teleport target x and y values based on key input
            */
            if (teleport_mode)
            {
                switch (action)
                {
                case MOVE_NW:
                    if (teleport_target_x > 0 && teleport_target_y > 0)
                    {
                        teleport_target_x--;
                        teleport_target_y--;
                    }
                    break;
                case MOVE_N:
                    if (teleport_target_y > 0)
                    {
                        teleport_target_y--;
                    }
                    break;
                case MOVE_NE:
                    if (teleport_target_x < BOARD_WIDTH - 1 && teleport_target_y > 0)
                    {
                        teleport_target_x++;
                        teleport_target_y--;
                    }
                    break;
                case MOVE_W:
                    if (teleport_target_x > 0)
                    {
                        teleport_target_x--;
                    }
                    break;
                case MOVE_E:
                    if (teleport_target_x < BOARD_WIDTH - 1)
                    {
                        teleport_target_x++;
                    }
                    break;
                case MOVE_SW:
                    if (teleport_target_x > 0 && teleport_target_y < BOARD_HEIGHT - 1)
                    {
                        teleport_target_x--;
                        teleport_target_y++;
                    }
                    break;
                case MOVE_S:
                    if (teleport_target_y < BOARD_HEIGHT - 1)
                    {
                        teleport_target_y++;
                    }
                    break;
                case MOVE_SE:
                    if (teleport_target_x < BOARD_WIDTH - 1 && teleport_target_y < BOARD_HEIGHT - 1)
                    {
                        teleport_target_x++;
                        teleport_target_y++;
                    }
                    break;
                default:
                    break;
                }
                // Reinsert current event to keep the game running
                // and keep game state consistent
                insert(event_queue, e);
                continue;
            }

            // no action taken; just reinsert the player event
            if (action == NO_ACTION)
            {
                Event *new_event = (Event *)malloc(sizeof(Event));

                new_event->time = e->time;
                new_event->type = ACTOR_PLAYER;
                new_event->actor.player = &d.player;

                insert(event_queue, new_event);
                free(e);
                continue;
            }
            if (action == TOGGLE_MONSTER_LIST)
            { // set monster list mode
                in_monster_list = true;
                monster_list_offset = 0;
                flushinp();             // Clear input buffer to avoid any leftover input
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }
            if (action == STAIRS_DOWN || action == STAIRS_UP)
            {
                int direction = (action == STAIRS_DOWN) ? -1 : 1;
                int old_level = d.level;
                handle_stairs(&d, direction);
                if (d.level != old_level)
                {
                    destroy_min_heap(event_queue);                      // Clear the old event queue
                    event_queue = create_min_heap(1000, event_compare); // Recreate a new event queue
                    schedule_next_event(event_queue, &d.player, 0, 1);  // Schedule player event for new level
                    for (int i = 0; i < d.num_monsters; i++)
                    {
                        schedule_next_event(event_queue, &d.monsters[i], 0, 0); // Schedule all monsters for the new level
                    }
                    run_pathfinding_methods(&d); // Recalculate paths for all monsters
                    free(e);                     // Free the old event since we're reinitializing
                    continue;
                }
            }
            else
            { // handle player movement
                switch (action)
                {
                case MOVE_NW:
                    move_pc(&d, -1, -1);
                    break;
                case MOVE_N:
                    move_pc(&d, 0, -1);
                    break;
                case MOVE_NE:
                    move_pc(&d, 1, -1);
                    break;
                case MOVE_W:
                    move_pc(&d, -1, 0);
                    break;
                case MOVE_E:
                    move_pc(&d, 1, 0);
                    break;
                case MOVE_SW:
                    move_pc(&d, -1, 1);
                    break;
                case MOVE_S:
                    move_pc(&d, 0, 1);
                    break;
                case MOVE_SE:
                    move_pc(&d, 1, 1);
                    break;
                case QUIT_GAME:
                    cleanup_ui();
                    goto game_cleanup;
                default:
                    break;
                }
                if (action != NO_ACTION)
                    run_pathfinding_methods(&d);
            }
        }
        else
        {
            move_monster(&d, e->actor.monster); // otherwise move the monster
        }

        // Reinsert the event into the queue for the next turn
        if (e->type == ACTOR_PLAYER)
        {
            schedule_next_event(event_queue, e->actor.player, e->time, 1);
        }
        else
        {
            schedule_next_event(event_queue, e->actor.monster, e->time, 0);
        }
        check_game_status(&d);
        free(e);
    }

    if (!d.player.is_alive)
        draw_game_over(false, &d);
    else
        draw_game_over(true, &d);

game_cleanup:
    //printf("destroying queue\n");
    while (!is_empty(event_queue))
    {
        Event *e = (Event *)extract_min(event_queue);
        free(e);
    }
    //printf("destroying min_heap\n");
    destroy_min_heap(event_queue);

    //printf("destroying dungeon\n");
    //destroy_dungeon(&d);

    //printf("cleaning up ui\n");
    cleanup_ui(); // Clean up ncurses UI

    //printf("what the dog doing\n");
    return 0;
}
