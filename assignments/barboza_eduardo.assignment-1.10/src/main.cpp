#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <utility> // for std::pair

#include "dungeon_related/dungeon.h"
#include "utils_and_features/pathfinding.h"
#include "utils_and_features/minHeap.h"
#include "user_interface_stuff/ui.h"
#include "user_interface_stuff/input.h"
#include "user_interface_stuff/movement.h"
#include "utils_and_features/globals.h"
#include "parsing/monster_parsing.h"
#include "parsing/item_parsing.h"
#include "dungeon_related/item_instance.h"
#include "dungeon_related/inventory.h"
#include "dungeon_related/combat.h"

/*
HELPER METHOD TO CHECK IF BOSS IS DEFEATED
*/
static bool boss_defeated(Dungeon *d)
{
    for (int i = 0; i < d->num_monsters; i++)
    {
        if (d->monsters[i].boss)
        {
            return !d->monsters[i].is_alive;
        }
    }
    return false;
}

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

    // init a book for casting spells
    ItemInstance *castBook = nullptr;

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
    d.player.hp = 100;
    d.player.damage = Dice{0, 1, 4}; // 0 + 1d4 dice

    // Place monsters in the dungeon.
    place_monsters(&d, num_monsters);
    place_items(&d, 10);

    // run pathfinding methods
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
    while (!is_empty(event_queue) && d.player.is_alive && !boss_defeated(&d))
    {

        /*
        IN MONSTER LIST MODE
        */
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

        /*
        PLAYER EVENT; EXTRACT MINIMUM EVENT FROM QUEUE
        */
        Event *e = (Event *)extract_min(event_queue);

        if (e->type == ACTOR_PLAYER)
        {
            regenerate(&d.player, e->time, PC_HP_REGEN_RATE, MANA_REGEN_RATE); // Regenerate player HP and mana

            // // — Heal on moss —
            // Cell &here = d.dungeon[d.player.y][d.player.x];
            // if (here.type == TERRAIN_HEAL_MOSS)
            // {
            //     d.player.hp = std::min(d.player.hp + 2, d.player.maxHp);
            // }

            /*
            RENDER GAME AND GET INPUT
            */
            draw_game(&d, false, 0);
            ch = getch();

            /*
            GET PLAYER INPUT
            */
            Action action = handle_input(ch);

            /*
            INVENTORY LISTING AND PICKUP
            */
            if (action == PICKUP_ITEM)
            {
                pickup_items(&d);       // Pick up items at the player's current location
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            LIST INVENTORY
            */
            if (action == LIST_INVENTORY)
            {
                display_inventory(&d);
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            LIST EQUIPMENT
            */
            if (action == LIST_EQUIPMENT)
            {
                display_equipment(&d);
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            WEAR ITEM
            */
            if (action == WEAR_ITEM)
            {
                wear_item(&d);          // Wear an item from the inventory
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            DROP ITEM
            */
            if (action == DROP_ITEM)
            {
                drop_item(&d);          // Drop an item from the inventory
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            DESTROY OR EXPUNGE
            */
            if (action == EXPUNGE_ITEM)
            {
                expunge_item(&d);       // Expunge an item from the inventory
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            INSPECT ITEM
            */
            if (action == INSPECT_ITEM)
            {
                inspect_item(&d);       // Inspect an item in the inventory
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            TOGGLE FOG OF WAR
            */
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

            /*
            TOGGLE TELEPORT MODE
            */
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

            /*
            RANDOM TELEPORTATION
            */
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

            /*
            IN LOOK AT MONSTER MODE
            */
            if (in_look_at_monster_mode)
            {
                /*
                ESC KEY; EXIT LOOK AT MONSTER MODE
                */
                if (ch == 27)
                {
                    in_look_at_monster_mode = false;
                    flushinp();             // Clear input buffer to avoid any leftover input
                    insert(event_queue, e); // Reinsert the player event to keep it active
                    continue;
                }

                /*
                't' KEY; LOOK AT MONSTER
                */
                if (action == TAKE_OFF_ITEM)
                {

                    Monster *m = nullptr;

                    for (int i = 0; i < d.num_monsters; i++)
                    {
                        Monster &candidate = d.monsters[i];
                        if (candidate.is_alive &&
                            candidate.x == monster_target_x &&
                            candidate.y == monster_target_y)
                        {

                            m = &candidate;
                            break;
                        }
                    }

                    if (m)
                    {
                        draw_monster_info(m);
                    }
                    else
                    { // TODO: make UI prettier :3
                        clear();
                        mvprintw(0, 0, "No monster found at (%d, %d)\n", monster_target_x, monster_target_y);
                        mvprintw(1, 0, "Press any key to continue...");
                        refresh();
                        getch();
                    }

                    insert(event_queue, e); // Reinsert the player event to keep it active
                    continue;
                }

                /*
                OTHERWISE ARROW KEYS; MOVE MONSTER TARGET
                */
                switch (action)
                {
                case MOVE_NW:
                    if (monster_target_x > 0 && monster_target_y > 0)
                    {
                        monster_target_x--;
                        monster_target_y--;
                    }
                    break;
                case MOVE_N:
                    if (monster_target_y > 0)
                    {
                        monster_target_y--;
                    }
                    break;
                case MOVE_NE:
                    if (monster_target_x < BOARD_WIDTH - 1 && monster_target_y > 0)
                    {
                        monster_target_x++;
                        monster_target_y--;
                    }
                    break;
                case MOVE_W:
                    if (monster_target_x > 0)
                    {
                        monster_target_x--;
                    }
                    break;
                case MOVE_E:
                    if (monster_target_x < BOARD_WIDTH - 1)
                    {
                        monster_target_x++;
                    }
                    break;
                case MOVE_SW:
                    if (monster_target_x > 0 && monster_target_y < BOARD_HEIGHT - 1)
                    {
                        monster_target_x--;
                        monster_target_y++;
                    }
                    break;
                case MOVE_S:
                    if (monster_target_y < BOARD_HEIGHT - 1)
                    {
                        monster_target_y++;
                    }
                    break;
                case MOVE_SE:
                    if (monster_target_x < BOARD_WIDTH - 1 && monster_target_y < BOARD_HEIGHT - 1)
                    {
                        monster_target_x++;
                        monster_target_y++;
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

            /*
            TAKE OFF ITEM
            */
            else if (action == TAKE_OFF_ITEM)
            {
                take_off_item(&d);      // Take off an item from the equipment
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            RANGED-ATTACK TARGETING MODE
            -- cursor keys move the *target* only
            -- ENTER fires (and consumes your turn)
            -- ESC cancels (no turn consumed)
            */
            if (in_ranged_mode)
            {
                // redraw with the blue “*” cursor
                // Action a = action;

                // 1) CANCEL (ESC key)
                if (ch == 27)
                { // ESC
                    in_ranged_mode = false;
                    insert(event_queue, e); // re-schedule THIS turn
                    continue;
                }

                // 2) CONFIRM (ENTER key)
                if (ch == 10)
                { // ENTER
                    // actually shoot
                    pc_ranged_attack(&d, ranged_target_x, ranged_target_y);
                    // schedule *next* player turn
                    schedule_next_event(event_queue, &d.player, e->time, 1);
                    free(e);
                    // in_ranged_mode = false;
                    continue;
                }

                // 3) MOVE CURSOR with arrow keys
                switch (action)
                {
                case MOVE_NW:
                    if (ranged_target_x > 0 && ranged_target_y > 0)
                    {
                        --ranged_target_x;
                        --ranged_target_y;
                    }
                    break;
                case MOVE_N:
                    if (ranged_target_y > 0)
                        --ranged_target_y;
                    break;
                case MOVE_NE:
                    if (ranged_target_x < BOARD_WIDTH - 1 && ranged_target_y > 0)
                    {
                        ++ranged_target_x;
                        --ranged_target_y;
                    }
                    break;
                case MOVE_W:
                    if (ranged_target_x > 0)
                        --ranged_target_x;
                    break;
                case MOVE_E:
                    if (ranged_target_x < BOARD_WIDTH - 1)
                        ++ranged_target_x;
                    break;
                case MOVE_SW:
                    if (ranged_target_x > 0 && ranged_target_y < BOARD_HEIGHT - 1)
                    {
                        --ranged_target_x;
                        ++ranged_target_y;
                    }
                    break;
                case MOVE_S:
                    if (ranged_target_y < BOARD_HEIGHT - 1)
                        ++ranged_target_y;
                    break;
                case MOVE_SE:
                    if (ranged_target_x < BOARD_WIDTH - 1 && ranged_target_y < BOARD_HEIGHT - 1)
                    {
                        ++ranged_target_x;
                        ++ranged_target_y;
                    }
                    break;
                default:
                    break;
                }

                // re-schedule same turn so no time passes while aiming
                insert(event_queue, e);
                continue;
            }

            /*
            TOGGLE RANGED MODE
            */
            if (action == RANGED_ATTACK)
            {
                /*
                Check if the player has a ranged weapon equipped.
                */
                if (!d.player.equipment[SLOT_RANGED])
                {
                    mvprintw(0, 0, "No ranged weapon equipped!");
                    refresh();
                    getch();
                    insert(event_queue, e); // Reinsert the player event to keep it active
                    continue;
                }

                /*
                Fall through to ranged attack mode.
                */
                in_ranged_mode = true;
                ranged_target_x = d.player.x;
                ranged_target_y = d.player.y;
                flushinp();             // Clear input buffer to avoid any leftover input
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            ENTER LOOK AT MONSTER MODE
            */
            if (action == LOOK_AT_MONSTER)
            {
                in_look_at_monster_mode = true;
                monster_target_x = d.player.x;
                monster_target_y = d.player.y;
                flushinp();             // Clear input buffer to avoid any leftover input
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            if (action == CAST_SPELL)
            {
                // 1) Choose a spell book from inventory
                std::vector<std::pair<int, ItemInstance *>> books;
                if (d.player.equipment[SLOT_BOOK1])
                    books.emplace_back(SLOT_BOOK1, d.player.equipment[SLOT_BOOK1]);
                if (d.player.equipment[SLOT_BOOK2])
                    books.emplace_back(SLOT_BOOK2, d.player.equipment[SLOT_BOOK2]);
                if (books.empty())
                {
                    mvprintw(0, 0, "No spell books equipped!");
                    insert(event_queue, e);
                    continue;
                }

                // prompt for book selection
                clear();
                mvprintw(0, 0, "Select a spell book to cast from:");
                for (size_t i = 0; i < books.size(); ++i)
                {
                    char key = 'a' + static_cast<char>(i);
                    Dice totalDamage = books[i].second->damage;

                    mvprintw(1 + static_cast<int>(i),
                             12,
                             "[%c] %s : Radius %d | Cost %d | Damage: %d+%dd%d",
                             key, books[i].second->name.c_str(), books[i].second->radius, books[i].second->manaCost,
                             totalDamage.base,
                             totalDamage.dice,
                             totalDamage.sides);
                }
                mvprintw(3, 0, "ESC to cancel");
                refresh();
                int choice = getch();

                if (choice == 27)
                {
                    in_cast_mode = false;
                    insert(event_queue, e);
                    continue;
                }

                int idx = choice - 'a';
                if (idx < 0 || idx >= static_cast<int>(books.size()))
                {
                    mvprintw(0, 0, "Invalid choice!");
                    refresh();
                    insert(event_queue, e);
                    continue;
                }

                // now books[idx].second is your selected spellbook
                castBook = books[idx].second;
                in_cast_mode = true;
                cast_target_x = d.player.x;
                cast_target_y = d.player.y;

                flushinp();
                insert(event_queue, e);
                continue;
            }

            // Later, in your “if (in_cast_mode)” block:
            if (in_cast_mode)
            {
                if (ch == 27)
                { // ESC
                    in_cast_mode = false;
                    insert(event_queue, e);
                    continue;
                }
                if (ch == 10)
                { // ENTER
                    pc_cast_spell(&d, cast_target_x, cast_target_y, castBook);
                    in_cast_mode = false; // up to you whether aim persists
                    schedule_next_event(event_queue, &d.player, e->time, 1);
                    free(e);
                    continue;
                }

                // Move cursor with arrow keys
                switch (action)
                {
                case MOVE_NW:
                    if (cast_target_x > 0 && cast_target_y > 0)
                    {
                        --cast_target_x;
                        --cast_target_y;
                    }
                    break;
                case MOVE_N:
                    if (cast_target_y > 0)
                        --cast_target_y;
                    break;
                case MOVE_NE:
                    if (cast_target_x < BOARD_WIDTH - 1 && cast_target_y > 0)
                    {
                        ++cast_target_x;
                        --cast_target_y;
                    }
                    break;
                case MOVE_W:
                    if (cast_target_x > 0)
                        --cast_target_x;
                    break;
                case MOVE_E:
                    if (cast_target_x < BOARD_WIDTH - 1)
                        ++cast_target_x;
                    break;
                case MOVE_SW:
                    if (cast_target_x > 0 && cast_target_y < BOARD_HEIGHT - 1)
                    {
                        --cast_target_x;
                        ++cast_target_y;
                    }
                    break;
                case MOVE_S:
                    if (cast_target_y < BOARD_HEIGHT - 1)
                        ++cast_target_y;
                    break;
                case MOVE_SE:
                    if (cast_target_x < BOARD_WIDTH - 1 && cast_target_y < BOARD_HEIGHT - 1)
                    {
                        ++cast_target_x;
                        ++cast_target_y;
                    }
                    break;
                default:
                    break;
                }

                insert(event_queue, e);
                continue;
            }

            /*
            TOGGLE MONSTER LIST
            */
            if (action == TOGGLE_MONSTER_LIST)
            { // set monster list mode
                in_monster_list = true;
                monster_list_offset = 0;
                flushinp();             // Clear input buffer to avoid any leftover input
                insert(event_queue, e); // Reinsert the player event to keep it active
                continue;
            }

            /*
            USE STAIRS
            */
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

            /*
            HANDLE PLAYER MOVEMENT
            */
            else
            {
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
                Cell &here = d.dungeon[d.player.y][d.player.x];
                if (here.type == TERRAIN_LAVA) {
                    set_message("You are on lava!");
                }
                if (action != NO_ACTION)
                    run_pathfinding_methods(&d);
            }

            /*
            NO ACTION; CONTINUE
            */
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
        }

        /*
        MONSTER'S TURN; MOVE MONSTER
        */
        else
        {
            regenerate(e->actor.monster, e->time, MONSTER_HP_REGEN_RATE, 0.0f); // Regenerate monster HP and mana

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
        check_game_status(&d); // check if move caused PC to die
        free(e);
    }

    if (!d.player.is_alive)
        draw_game_over(false, &d);
    else
        draw_game_over(true, &d);

game_cleanup:
    // printf("destroying queue\n");
    while (!is_empty(event_queue))
    {
        Event *e = (Event *)extract_min(event_queue);
        free(e);
    }
    // printf("destroying min_heap\n");
    destroy_min_heap(event_queue);

    // printf("destroying dungeon\n");
    // destroy_dungeon(&d);

    // printf("cleaning up ui\n");
    cleanup_ui(); // Clean up ncurses UI

    // printf("what the dog doing\n");
    return 0;
}
