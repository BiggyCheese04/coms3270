#include <cstdlib>
#include <cstdio>

#include "dungeon.h"
#include "combat.h"
#include "../parsing/dice.h"

// Roll a Dice: base + num × [1..sides]
static int roll_dice(const Dice &di)
{
    int total = di.base;

    // roll the dice
    for (int i = 0; i < di.dice; ++i)
    {
        total += (rand() % di.sides) + 1;
    }

    return total;
}

void pc_attack(Dungeon *d, int tx, int ty)
{
    for (int i = 0; i < d->num_monsters; ++i)
    {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == tx && m.y == ty)
        {
            int dmg = 0;
            // base PC damage if no weapon
            if (!d->player.equipment[SLOT_WEAPON])
            {
                dmg += roll_dice(d->player.damage);
            }
            // plus all equipped items
            for (int s = 0; s < SLOT_COUNT; ++s)
            {
                if (auto *it = d->player.equipment[s])
                {
                    dmg += roll_dice(it->damage);
                }
            }
            m.hp -= dmg;

            // **show message**
            mvprintw(0, 0, "You hit the %s for %d damage!", m.name.c_str(), dmg);
            refresh();
            getch();

            if (m.hp <= 0)
            {
                check_and_resolve_collision(d, tx, ty, nullptr);
            }
            return;
        }
    }
    // no monster found
    mvprintw(0, 0, "No monster to attack at (%d,%d)", tx, ty);
    refresh();
    getch();
}

void pc_ranged_attack(Dungeon *d, int tx, int ty)
{
    auto *w = d->player.equipment[SLOT_RANGED];
    if (!w)
    {
        mvprintw(0, 0, "No ranged weapon equipped!");
        refresh();
        getch();
        return;
    }
    if (!has_line_of_sight(d, d->player.x, d->player.y, tx, ty))
    {
        mvprintw(0, 0, "No clear shot!");
        refresh();
        getch();
        return;
    }
    for (int i = 0; i < d->num_monsters; i++)
    {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == tx && m.y == ty)
        {
            int dmg = roll_dice(w->damage);
            m.hp -= dmg;

            // **show message**
            mvprintw(0, 0, "You shoot the %s for %d damage!", m.name.c_str(), dmg);
            refresh();
            getch();

            if (m.hp <= 0)
            {
                check_and_resolve_collision(d, tx, ty, nullptr);
            }
            return;
        }
    }
    mvprintw(0, 0, "No monster at (%d,%d)!", tx, ty);
    refresh();
    getch();
}

void monster_attack(Dungeon *d, Monster *m)
{
    // Roll monster's damage once
    int dmg = roll_dice(m->damage);
    d->player.hp -= dmg;
    if (d->player.hp <= 0)
    {
        d->player.is_alive = false;
    }
}