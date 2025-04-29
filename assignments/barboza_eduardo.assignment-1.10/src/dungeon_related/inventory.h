#ifndef INVENTORY_H
#define INVENTORY_H

#include "../dungeon_related/dungeon.h"

/*
HANDLE INVENTORY RELATED STUFF, ITEM PICKUP,
AND WILL LATER HANDLE INVENTORY
*/

// Pick up all items at the PC’s current cell (’,’ key).
void pickup_items(Dungeon* d);

// Wear an item from carry into the correct equipment slot (’w’ key).
void wear_item(Dungeon* d);

// Take off an item from equipment back into carry (’t’ key).
void take_off_item(Dungeon* d);

// Drop an item from carry to the floor at PC’s position (’d’ key).
void drop_item(Dungeon* d);

// Expunge (destroy) an item from carry permanently (’x’ key).
void expunge_item(Dungeon* d);

// Inspect an item in carry, showing its full description (’I’ key).
void inspect_item(Dungeon* d);

//display player inventory
void display_equipment(Dungeon* d);

// Displays the player's inventory.
void display_inventory(Dungeon *d);

#endif
