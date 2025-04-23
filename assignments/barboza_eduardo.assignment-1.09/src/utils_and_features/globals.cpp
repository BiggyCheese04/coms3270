#include "globals.h"

//init fog of war mode OFF
bool fog_free_mode = false;

//init teleport mode OFF
bool teleport_mode = false;
int teleport_target_x = 0;
int teleport_target_y = 0;

//init target monster mode OFF
bool in_look_at_monster_mode = false; // Flag to indicate if the player is in look-at-monster mode
int monster_target_x = 0; // X coordinate of the monster being looked at
int monster_target_y = 0; // Y coordinate of the monster being looked at
