#include <ncurses.h>
#include <stdlib.h>
#include <sstream>
#include <vector>
#include <cmath>

#include "ui.h"
#include "../utils_and_features/globals.h"
#include "../dungeon_related/dungeon.h"
#include "../dungeon_related/item_instance.h"
#include "../dungeon_related/equipment.h"

static std::string last_message;

void set_message(const std::string &msg)
{
    last_message = msg;
}

void init_ui()
{
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    use_default_colors();

    // Note: pair 0 is the default—don’t reassign it.
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    init_pair(4, COLOR_BLUE, COLOR_BLACK);
    init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(6, COLOR_CYAN, COLOR_BLACK);
    init_pair(7, COLOR_WHITE, COLOR_BLACK);
}

// helper to find a monster pointer at (x,y), or nullptr
static Monster *monster_at(Dungeon *d, int x, int y)
{
    for (int i = 0; i < d->num_monsters; ++i)
    {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == x && m.y == y)
        {
            return &m;
        }
    }
    return nullptr;
}

// helper to find an item pointer at (x,y), or nullptr
static ItemInstance *item_at(Dungeon *d, int x, int y)
{
    for (auto *it : d->items)
    {
        if (it->x == x && it->y == y)
        {
            return it;
        }
    }
    return nullptr;
}

void draw_game(Dungeon *d, bool show_monster_list, int offset)
{
    clear();

    // draw top border
    attron(COLOR_PAIR(7));
    mvhline(0, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(7));

    // compute visible window
    int dispStartX = std::max(0, d->player.x - 2);
    int dispStartY = std::max(0, d->player.y - 2);
    int dispEndX = std::min(BOARD_WIDTH - 1, d->player.x + 2);
    int dispEndY = std::min(BOARD_HEIGHT - 1, d->player.y + 2);

    // precompute ground lights
    std::vector<std::pair<int, int>> groundLights;
    for (auto *it : d->items)
    {
        if (it->type == '_')
        {
            groundLights.emplace_back(it->x, it->y);
        }
    }

    for (int y = 0; y < BOARD_HEIGHT; ++y)
    {
        // left/right borders
        attron(COLOR_PAIR(7));
        mvaddch(y + 1, 0, '|');
        mvaddch(y + 1, BOARD_WIDTH + 1, '|');
        attroff(COLOR_PAIR(7));

        for (int x = 0; x < BOARD_WIDTH; ++x)
        {
            char baseCell = d->dungeon[y][x].value;
            int terrain = d->dungeon[y][x].type;
            bool fogFree = fog_free_mode;
            bool cellIsVisible = fogFree || (x >= dispStartX && x <= dispEndX && y >= dispStartY && y <= dispEndY);

            // check ground light
            bool groundLit = false;
            for (auto &gl : groundLights)
            {
                if (std::abs(gl.first - x) <= 2 && std::abs(gl.second - y) <= 2)
                {
                    groundLit = true;
                    break;
                }
            }
            if (!fogFree && groundLit)
            {
                cellIsVisible = true;
            }

            // update memory only when truly visible (terrain or item)
            if (cellIsVisible && !fogFree)
            {
                d->player.memory[y][x] = baseCell;
            }

            // find monster & decide reveal: now any visible monster is shown
            Monster *monster = monster_at(d, x, y);
            bool revealMonster = monster && cellIsVisible;
            

            bool isPlayer = cellIsVisible && x == d->player.x && y == d->player.y;

            // find item (only if we’re not going to draw a monster)
            ItemInstance *item = nullptr;
            if (!revealMonster && cellIsVisible)
            {
                item = item_at(d, x, y);
            }

            // choose what to draw
            char displayChar;
            int colorPair;

            if (revealMonster)
            {
                // monster overrides everything
                displayChar = monster->type;
                colorPair = monster->color == COLOR_BLACK
                                ? 7
                                : monster->color;
            }
            else if (isPlayer)
            {
                displayChar = '@';
                colorPair = COLOR_YELLOW;
            }
            else if (item)
            {
                // items when visible
                displayChar = item->type;
                colorPair = item->color == COLOR_BLACK
                                ? 7
                                : item->color;
            }
            else if (cellIsVisible)
            {
                // terrain / PC
                displayChar = baseCell;
                if (displayChar == '@')
                {
                    colorPair = COLOR_YELLOW;
                }
                else if (displayChar == '.')
                {
                    colorPair = 7;
                }
                else if (displayChar == '#')
                {
                    colorPair = COLOR_BLUE;
                }
                else if (displayChar == '<' || displayChar == '>')
                {
                    colorPair = COLOR_MAGENTA;
                }
                else if (terrain == TERRAIN_LAVA)
                {
                    colorPair = COLOR_RED;
                }
                else
                {
                    colorPair = 7;
                }
            }
            else
            {
                // fog: show memory
                displayChar = d->player.memory[y][x];
                if (displayChar == '@')
                {
                    colorPair = COLOR_YELLOW;
                }
                else if (displayChar == '.')
                {
                    colorPair = 7;
                }
                else if (displayChar == '#')
                {
                    colorPair = COLOR_BLUE;
                }
                else
                {
                    colorPair = 7;
                }
            }

            // draw the cell
            attron(COLOR_PAIR(colorPair));
            mvaddch(y + 1, x + 1, displayChar);
            attroff(COLOR_PAIR(colorPair));
        }
    }

    // bottom border
    attron(COLOR_PAIR(7));
    mvhline(BOARD_HEIGHT + 1, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(7));

    // status line...
    {
        int totalSpeed = d->player.speed;
        Dice totalDamage = d->player.damage;
        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            auto *it = d->player.equipment[i];
            if (it)
            {
                totalSpeed += it->speed;
                totalDamage.base += it->damage.base;
                totalDamage.dice += it->damage.dice;
            }
        }
        mvprintw(BOARD_HEIGHT + 2, 0,
                 "PC HP:%3d Mana:%3d Speed:%2d Dmg:%d+%dd%d Lv:%d Mons:%d",
                 d->player.hp, d->player.mana,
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
    if (in_ranged_mode)
    {
        attron(COLOR_PAIR(4) | A_BOLD); // color is blue
        mvaddch(ranged_target_y + 1, ranged_target_x + 1, '*');
        attroff(COLOR_PAIR(4) | A_BOLD);
    }

    extern bool in_cast_mode;
    extern int cast_target_x;
    extern int cast_target_y;
    if (in_cast_mode)
    {
        // magenta color for cast mode
        attron(COLOR_PAIR(5) | A_BOLD); // color is magenta
        mvaddch(cast_target_y + 1, cast_target_x + 1, '*');
        attroff(COLOR_PAIR(5) | A_BOLD);
    }

    if (show_monster_list)
    {
        draw_monster_list(d, offset);
    }
    else
    { // STATUS AND CONTROLS
        mvprintw(24, 0, "w: wear item | t: take off item | i: inventory | e: equipment | m: monster list");
        // mvprintw(25, 0, "I: inspect item | L: Look at monster");

        if (fog_free_mode)
        {
            mvprintw(25, 0, "a: aim | c: cast spell | I: inspect item | L: Look at monster | Fog OFF (f to toggle)");
        }
        else
        {
            mvprintw(25, 0, "a: aim | c: cast spell | I: inspect item | L: Look at monster | Fog ON (f to toggle)");
        }

        // teleport status
        if (teleport_mode)
        {
            mvprintw(26, 0, "Teleport mode active (use movement keys, g to confirm, r for random)");
        }
        else
        {
            mvprintw(26, 0, "Press 'g' to enter teleport mode!");
        }

        // look at monster status
        if (in_look_at_monster_mode)
        {
            mvprintw(27, 0, "Look at monster mode active! Confirm inspection with 't' (ESC to exit)");
        }
    }

    // last‐message box
    if (!last_message.empty())
    {
        int h = 3, w = COLS, y0 = LINES - h, x0 = 0;
        WINDOW *msg = newwin(h, w, y0, x0);
        box(msg, 0, 0);
        mvwprintw(msg, 1, 2, "%s", last_message.c_str());
        wrefresh(msg);
        delwin(msg);
    }

    refresh();
}

void draw_monster_info(Monster *m)
{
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

void draw_monster_list(Dungeon *d, int offset)
{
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

void draw_game_over(bool victory, Dungeon *d)
{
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

void cleanup_ui()
{
    endwin();
}
