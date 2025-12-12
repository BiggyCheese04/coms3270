#include <cstdlib>
#include <cstdio>
#include <string>
#include <ncurses.h>

#include "dungeon.h"
#include "combat.h"
#include "../parsing/dice.h"
#include "../user_interface_stuff/ui.h"

// Roll a Dice: base + num × [1..sides]
static int roll_dice(const Dice &di)
{
    int total = di.base;
    for (int i = 0; i < di.dice; ++i)
    {
        total += (rand() % di.sides) + 1;
    }
    return total;
}

// Helper: show a small centered pop-up with your message
static void show_popup(const std::string &msg)
{
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    int h = 3;
    int w = static_cast<int>(msg.size()) + 4;
    int y = (rows - h) / 2;
    int x = (cols - w) / 2;

    WINDOW *win = newwin(h, w, y, x);
    box(win, 0, 0);
    mvwprintw(win, 1, 2, "%s", msg.c_str());
    wrefresh(win);

    getch(); // wait for any key
    delwin(win);
}

void pc_attack(Dungeon *d, int tx, int ty)
{
    for (int i = 0; i < d->num_monsters; ++i)
    {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == tx && m.y == ty)
        {
            // damage roll
            int dmg = roll_dice(d->player.damage);
            for (int s = 0; s < SLOT_COUNT; ++s)
            {
                if (auto *it = d->player.equipment[s])
                {
                    dmg += roll_dice(it->damage);
                }
            }
            m.hp -= dmg;

            // pop-up
            show_popup("You hit the " + m.name + " for " + std::to_string(dmg) + " damage!");

            if (m.hp <= 0)
            {
                check_and_resolve_collision(d, tx, ty, nullptr);
            }
            return;
        }
    }

    // no monster there
    show_popup("No monster to attack at (" +
               std::to_string(tx) + "," + std::to_string(ty) + ")");
}

void pc_ranged_attack(Dungeon *d, int tx, int ty)
{
    auto *w = d->player.equipment[SLOT_RANGED];
    if (!w)
    {
        show_popup("No ranged weapon equipped!");
        return;
    }
    if (!has_line_of_sight(d, d->player.x, d->player.y, tx, ty))
    {
        show_popup("No clear shot!");
        return;
    }
    for (int i = 0; i < d->num_monsters; ++i)
    {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == tx && m.y == ty)
        {
            int dmg = roll_dice(w->damage);
            m.hp -= dmg;

            show_popup("You shoot the " + m.name + " for " + std::to_string(dmg) + " damage!");

            if (m.hp <= 0)
            {
                check_and_resolve_collision(d, tx, ty, nullptr);
            }
            return;
        }
    }

    show_popup("No monster at (" +
               std::to_string(tx) + "," + std::to_string(ty) + ")!");
}

void pc_cast_spell(Dungeon *d, int tx, int ty, ItemInstance *book)
{
    Player &p = d->player;
    if (p.mana < book->manaCost)
    {
        show_popup("Not enough mana to cast " + book->name + "!");
        return;
    }
    p.mana -= book->manaCost;

    int hits = 0;
    int base = book->damage.base;
    int dice = book->damage.dice;
    int sides = book->damage.sides;

    for (int i = 0; i < d->num_monsters; ++i)
    {
        Monster &m = d->monsters[i];
        if (!m.is_alive)
            continue;
        int dx = abs(m.x - tx), dy = abs(m.y - ty);
        if (dx * dx + dy * dy <= book->radius * book->radius)
        {
            int dmg = base;
            for (int r = 0; r < dice; ++r)
            {
                dmg += (rand() % sides) + 1;
            }
            m.hp -= dmg;
            ++hits;
            if (m.hp <= 0)
            {
                check_and_resolve_collision(d, m.x, m.y, nullptr);
            }
        }
    }

    show_popup("You cast " + book->name + ", hitting " +
               std::to_string(hits) + " monster(s)!");
}

void monster_attack(Dungeon *d, Monster *m)
{
    int dmg = roll_dice(m->damage);
    d->player.hp -= dmg;
    if (d->player.hp <= 0)
    {
        d->player.is_alive = false;
    }

    // both a pop-up and a bottom‐line if you like:
    show_popup(m->name + " attacks you for " + std::to_string(dmg) + " damage!");
    set_message(m->name + " hits you for " + std::to_string(dmg) + " dmg");
}
