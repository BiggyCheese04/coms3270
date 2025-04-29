#include <cstdlib>
#include <cstdio>

#include "dungeon.h"
#include "combat.h"
#include "../parsing/dice.h"

// Roll a Dice: base + num × [1..sides]
static int roll_dice(const Dice &di) {
    int total = di.base;

    //roll the dice
    for (int i = 0; i < di.dice; ++i) {
        total += (rand() % di.sides) + 1;
    }

    return total;
}

void pc_attack(Dungeon *d, int tx, int ty) {
    // Find the target monster
    for (int i = 0; i < d->num_monsters; ++i) {
        Monster &m = d->monsters[i];
        if (m.is_alive && m.x == tx && m.y == ty) {
            // Calculate PC damage: base only if no weapon + all equipped items
            int dmg = 0;
            if (!d->player.equipment[SLOT_WEAPON]) {
                dmg += roll_dice(d->player.damage);
            }
            for (int s = 0; s < SLOT_COUNT; ++s) {
                auto *it = d->player.equipment[s];
                if (it) {
                    dmg += roll_dice(it->damage);
                }
            }
            m.hp -= dmg;
            // If monster dies, remove it
            if (m.hp <= 0) {
                check_and_resolve_collision(d, tx, ty, nullptr);
            }
            return; // one attack per turn
        }
    }
}

void pc_ranged_attack(Dungeon *d, int tx, int ty) {
    // 1) Must have a ranged weapon equipped:
    auto *w = d->player.equipment[SLOT_RANGED];
    if (!w) {
      mvprintw(0, 0, "You have no ranged weapon equipped!"); refresh(); getch();
      return;
    }
    // 2) Must have line‐of‐sight:
    if (!has_line_of_sight(d, d->player.x, d->player.y, tx, ty)) {
      mvprintw(0, 0, "No clear shot!"); refresh(); getch();
      return;
    }
    // 3) Find and damage the monster:
    for (int i = 0; i < d->num_monsters; i++) {
      auto &m = d->monsters[i];
      if (m.is_alive && m.x == tx && m.y == ty) {
        int dmg = roll_dice(w->damage);
        m.hp -= dmg;
        if (m.hp <= 0) {
          check_and_resolve_collision(d, tx, ty, nullptr);
        }
        return;
      }
    }
    mvprintw(0, 0, "No monster at (%d,%d)!", tx, ty); refresh(); getch();
  }

void monster_attack(Dungeon *d, Monster *m) {
    // Roll monster's damage once
    int dmg = roll_dice(m->damage);
    d->player.hp -= dmg;
    if (d->player.hp <= 0) {
        d->player.is_alive = false;
    }
}