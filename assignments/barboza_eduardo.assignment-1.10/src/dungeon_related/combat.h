// combat.h
#ifndef COMBAT_H
#define COMBAT_H

#include "dungeon.h"

// Player attacks the monster at (tx, ty).
void pc_attack(Dungeon *d, int tx, int ty);

//Player ranged attacks monster at (tx, ty).
void pc_ranged_attack(Dungeon *d, int tx, int ty);

// Monster attacks the player.
void monster_attack(Dungeon *d, Monster *m);


#endif // COMBAT_H
