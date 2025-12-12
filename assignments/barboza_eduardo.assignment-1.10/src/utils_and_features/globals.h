#ifndef GLOBALS_H
#define GLOBALS_H

//teleport mode
extern bool fog_free_mode;

//teleport mode
extern bool teleport_mode;
extern int teleport_target_x;
extern int teleport_target_y;

//look at monster mode
extern bool in_look_at_monster_mode;
extern int monster_target_x;
extern int monster_target_y;

//ranged attack mode
extern bool in_ranged_mode;
extern int ranged_target_x;
extern int ranged_target_y;

//spell cast mode
extern bool in_cast_mode;
extern int cast_target_x;
extern int cast_target_y;

#endif // GLOBALS_H
