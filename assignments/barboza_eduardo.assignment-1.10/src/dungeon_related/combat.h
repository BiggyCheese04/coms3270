// combat.h
#ifndef COMBAT_H
#define COMBAT_H

#include "dungeon.h"

//void regenCharacter(Dungeon *d, int currentTime);

// Player attacks the monster at (tx, ty).
void pc_attack(Dungeon *d, int tx, int ty);

//Player ranged attacks monster at (tx, ty).
void pc_ranged_attack(Dungeon *d, int tx, int ty);

// Cast a spell from a book at (tx,ty).  Deducts mana and applies damage to all
// monsters within book->radius of the target cell.
void pc_cast_spell(Dungeon *d, int tx, int ty, ItemInstance *book);


// Monster attacks the player.
void monster_attack(Dungeon *d, Monster *m);


#endif // COMBAT_H
