#include <ncurses.h>
#include "ui.h"
#include "../utils_and_features/globals.h"
#include "../dungeon_related/dungeon.h"
#include <stdlib.h>
#include <sstream>

void init_ui() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    use_default_colors();

    // Initialize color pairs
    init_pair(COLOR_BLACK, COLOR_WHITE, COLOR_BLACK); // Render black as white
    init_pair(COLOR_RED, COLOR_RED, COLOR_BLACK);
    init_pair(COLOR_GREEN, COLOR_GREEN, COLOR_BLACK);
    init_pair(COLOR_YELLOW, COLOR_YELLOW, COLOR_BLACK);
    init_pair(COLOR_BLUE, COLOR_BLUE, COLOR_BLACK);
    init_pair(COLOR_MAGENTA, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(COLOR_CYAN, COLOR_CYAN, COLOR_BLACK);
    init_pair(COLOR_WHITE, COLOR_WHITE, COLOR_BLACK);
}

void draw_game(Dungeon *d, bool show_monster_list, int offset) {
    clear();
    // Draw board border.
    attron(COLOR_PAIR(6));
    mvhline(0, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(6));

    // Visible region (5x5 window centered on PC) when fog is enabled.
    int dispStartX = d->player.x - 2;
    int dispStartY = d->player.y - 2;
    int dispEndX = d->player.x + 2;
    int dispEndY = d->player.y + 2;
    if (dispStartX < 0)
        dispStartX = 0;
    if (dispStartY < 0)
        dispStartY = 0;
    if (dispEndX >= BOARD_WIDTH)
        dispEndX = BOARD_WIDTH - 1;
    if (dispEndY >= BOARD_HEIGHT)
        dispEndY = BOARD_HEIGHT - 1;

    /*
    LOOP THROUGH BOARD
    */
    for (int y = 0; y < BOARD_HEIGHT; y++)
    {
        //color
        attron(COLOR_PAIR(6));
        mvaddch(y + 1, 0, '|');
        mvaddch(y + 1, BOARD_WIDTH + 1, '|');
        attroff(COLOR_PAIR(6));

        for (int x = 0; x < BOARD_WIDTH; x++)
        {
            char baseCell = d->dungeon[y][x].value;
            bool cellIsVisible = false;
            if (fog_free_mode)
            {
                // Fog OFF: show all cells, but do not update memory.
                cellIsVisible = true;
            }
            else
            {
                // Fog ON: only cells within [dispStartX,dispEndX]×[dispStartY,dispEndY] are currently visible.
                if (x >= dispStartX && x <= dispEndX && y >= dispStartY && y <= dispEndY)
                {
                    cellIsVisible = true;
                }
            }

            char cell;
            if (cellIsVisible)
            {
                // When visible, start with the dungeon’s base value.
                cell = baseCell;
                // If cell is floor or corridor and no character occupies it, overlay an item.
                bool occupied = ((x == d->player.x) && (y == d->player.y));
                if (!occupied && (baseCell == '.' || baseCell == '#'))
                {
                    // Check if any item is placed here.
                    for (auto item : d->items)
                    {
                        if (item->x == x && item->y == y)
                        {
                            cell = item->type;
                            break;
                        }
                    }
                }
                // When fog is ON, update player's memory for visible cells.
                if (!fog_free_mode)
                {
                    d->player.memory[y][x] = cell;
                }
            }
            else
            {
                // Not visible: use player's previous memory.
                cell = d->player.memory[y][x];
            }

            // Set color based on the final cell symbol.
            // Determine color based on monsters, items, or cell type
            int color = COLOR_WHITE; // Default to white
            Monster *monster = nullptr;
            // Check for monster at (x, y)
            for (int i = 0; i < d->num_monsters; ++i)
            {
                if (d->monsters[i].is_alive && d->monsters[i].x == x && d->monsters[i].y == y)
                {
                    monster = &d->monsters[i];
                    break;
                }
            }

            ItemInstance *item = nullptr;
            // Check for item at (x, y)
            for (auto it : d->items)
            {
                if (it->x == x && it->y == y)
                {
                    item = it;
                    break;
                }
            }

            if (monster)
            {
                color = monster->color;
                if (color == COLOR_BLACK)
                    color = COLOR_WHITE; // Render black as white
            }
            else if (item)
            {
                color = item->color;
                if (color == COLOR_BLACK)
                    color = COLOR_WHITE;
            }
            else
            {
                // Fallback to cell type colors
                if (cell == '.')
                {
                    color = COLOR_WHITE;
                }
                else if (cell == '@')
                {
                    color = COLOR_YELLOW;
                }
                else if (cell == '#')
                {
                    color = COLOR_BLUE;
                }
                else if (cell == '<' || cell == '>')
                {
                    color = COLOR_MAGENTA;
                }
                else
                {
                    color = COLOR_WHITE;
                }
            }

            // Apply color and draw
            attron(COLOR_PAIR(color));
            mvaddch(y + 1, x + 1, cell);
            attroff(COLOR_PAIR(color));
        }
    }
    
    //draw bottom border
    attron(COLOR_PAIR(6));
    mvhline(BOARD_HEIGHT + 1, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(6));

    {
        //base + equpment bonuses
        int totalSpeed = d->player.speed;
        Dice totalDamage = d->player.damage;
        for (int i = 0; i < SLOT_COUNT; i++) {
            auto *it = d->player.equipment[i];
            if (!it) continue;
            totalSpeed += it->speed;
            totalDamage.base += it->damage.base;
            totalDamage.dice += it->damage.dice;
            //we leave the sides unchanged - will still see our 1d4 
        }
        mvprintw(BOARD_HEIGHT + 2, 0,
                "PC HP: %3d | Speed: %2d | Damage: %d+%dd%d | Floor Level: %d | Monsters Remaining: %d",
                d->player.hp, 
                totalSpeed,
                totalDamage.base, 
                totalDamage.dice,
                totalDamage.sides,
                d->level, 
                count_alive_monsters(d));
    }

    // Draw the teleport cursor if teleport mode is active.
    extern bool teleport_mode;
    extern int teleport_target_x;
    extern int teleport_target_y;
    if (teleport_mode)
    {
        attron(COLOR_PAIR(2) | A_BOLD);
        // Adjust for border offset.
        mvaddch(teleport_target_y + 1, teleport_target_x + 1, '*');
        attroff(COLOR_PAIR(2) | A_BOLD);
    }

    // draw monster target cursor if in look at monster mode
    extern bool in_look_at_monster_mode;
    extern int monster_target_x;
    extern int monster_target_y;
    if (in_look_at_monster_mode)
    {
        attron(COLOR_PAIR(3) | A_BOLD); // color is red
        mvaddch(monster_target_y + 1, monster_target_x + 1, '*');
        attroff(COLOR_PAIR(3) | A_BOLD);
    }

    extern bool in_ranged_mode;
    extern int ranged_target_x;
    extern int ranged_target_y;
    if (in_ranged_mode) {
        attron(COLOR_PAIR(4) | A_BOLD); // color is blue
        mvaddch(ranged_target_y + 1, ranged_target_x + 1, '*');
        attroff(COLOR_PAIR(4) | A_BOLD);
    }

    if (show_monster_list)
    {
        draw_monster_list(d, offset);
    }
    else {  //STATUS AND CONTROLS
        mvprintw(24, 0, "w: wear item | t: take off item | i: inventory | e: equipment | m: monster list");
        //mvprintw(25, 0, "I: inspect item | L: Look at monster");
        
        if (fog_free_mode)
        {
            mvprintw(25, 0, "I: inspect item | L: Look at monster | Fog OFF (f to toggle)");
        }
        else
        {
            mvprintw(25, 0, "I: inspect item | L: Look at monster | Fog ON (f to toggle)");
        }
        
        //teleport status
        if (teleport_mode)
        {
            mvprintw(26, 0, "Teleport mode active (use movement keys, g to confirm, r for random)");
        }
        else
        {
            mvprintw(26, 0, "Press 'g' to enter teleport mode!");
        }

        //look at monster status
        if (in_look_at_monster_mode) 
        {
            mvprintw(27, 0, "Look at monster mode active! Confirm inspection with 't' (ESC to exit)");
        }


    }
    refresh();
}

void draw_monster_info(Monster *m) {
    clear();
    int line = 0;

    mvprintw(line++, 0, "Name:     %s", m->name.c_str());
    mvprintw(line++, 0, "HP:       %d", m->hp);
    mvprintw(line++, 0, "Damage:   %d+%dd%d",
             m->damage.base, m->damage.dice, m->damage.sides);

    mvprintw(line++, 0, "Desc:");
    {
        std::istringstream descs(m->description);
        std::string dl;
        while (std::getline(descs, dl) && line < LINES - 2)
        {
            mvprintw(line++, 2, "%s", dl.c_str());
        }
    }

    mvprintw(line++, 0, "Abilities:");
    for (auto &a : m->abilities)
    {
        mvprintw(line++, 2, "%s", a.c_str());
        if (line >= LINES - 2)
            break;
    }

    // now really list out the attributes
    mvprintw(line++, 0, "Attributes:");
    mvprintw(line++, 2, "Speed:  %d", m->speed);
    mvprintw(line++, 2, "Rarity: %d", m->rarity);
    mvprintw(line++, 2, "Unique: %s", m->unique ? "Yes" : "No");
    mvprintw(line++, 2, "Symbol: %c", m->type);
    mvprintw(line++, 2, "Color:  %d", m->color);

    mvprintw(line++, 0, "Inventory:");
    for (auto it : m->inventory)
    {
        mvprintw(line++, 2, "%s (%c)", it->name.c_str(), it->type);
        if (line >= LINES - 2)
            break;
    }

    mvprintw(LINES - 1, 0, "Press any key to continue...");
    refresh();
    getch();
}

void draw_monster_list(Dungeon *d, int offset) {
    clear();
    int list_top = 3;
    int list_bottom = LINES - 6;
    int max_lines = list_bottom - list_top + 1;
    attron(A_BOLD);
    mvprintw(1, (COLS - 12) / 2, "MONSTER LIST");
    for (int x = 10; x < COLS - 10; x++)
    {
        mvaddch(list_top - 1, x, '-');
        mvaddch(list_bottom + 1, x, '-');
    }
    attroff(A_BOLD);

    int y = list_top;
    for (int i = offset; i < d->num_monsters && i < offset + max_lines; i++)
    {
        Monster *m = &d->monsters[i];
        if (!m->is_alive)
            continue;
        int dx = m->x - d->player.x;
        int dy = m->y - d->player.y;
        // Print monster symbol in red.
        attron(COLOR_PAIR(3));
        mvprintw(y, 12, "%c", m->type);
        attroff(COLOR_PAIR(3));
        // Print the rest of the line in default color.
        mvprintw(y, 14, ": %2d %s and %2d %s",
                 abs(dy), dy > 0 ? "south" : "north",
                 abs(dx), dx > 0 ? "east" : "west");
        y++;
    }
    mvprintw(list_bottom + 2, 12, "Use arrows to scroll, ESC to exit");
    mvprintw(list_bottom + 3, 12, "Monsters Remaining: %d", count_alive_monsters(d));
}

void draw_game_over(bool victory, Dungeon *d) {
    clear();
    if (victory)
    {
        attron(COLOR_PAIR(2) | A_BOLD);
        mvprintw(LINES / 2, (COLS - 28) / 2, "VICTORY! Boss monster slain!");
        attroff(COLOR_PAIR(2) | A_BOLD);
    }
    else
    {
        attron(COLOR_PAIR(3) | A_BOLD);
        mvprintw(LINES / 2, (COLS - 21) / 2, "YOU DIED! Game Over!");
        attroff(COLOR_PAIR(3) | A_BOLD);
    }
    refresh();
    napms(2000); // Pause to let player see the message.
}

void cleanup_ui(){
    endwin();
}
