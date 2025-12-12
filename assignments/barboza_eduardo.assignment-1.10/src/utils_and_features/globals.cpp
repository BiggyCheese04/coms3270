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

//init ranged attack mode OFF
bool in_ranged_mode = false;
int ranged_target_x = 0; // X coordinate of the target for ranged attack
int ranged_target_y = 0; // Y coordinate of the target for ranged attack

bool in_cast_mode = false; // Flag to indicate if the player is in cast mode
int cast_target_x = 0; // X coordinate of the target for casting a spell
int cast_target_y = 0; // Y coordinate of the target for casting a spell
