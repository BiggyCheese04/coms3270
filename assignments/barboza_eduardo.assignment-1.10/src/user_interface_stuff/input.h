// File: input.h
#ifndef INPUT_H
#define INPUT_H

#include "../dungeon_related/dungeon.h"

typedef enum {
    MOVE_NW, MOVE_N, MOVE_NE,
    MOVE_W,  REST,    MOVE_E,
    MOVE_SW, MOVE_S,  MOVE_SE,
    STAIRS_DOWN,
    STAIRS_UP,
    TOGGLE_MONSTER_LIST,
    QUIT_GAME,
    FOG_TOGGLE,
    TELEPORT,
    TELEPORT_RANDOM,
    WEAR_ITEM,  //prompts for equipment slot. if item of that type already equipped, items are swapped
    TAKE_OFF_ITEM,  //prompts for equipment slot. Item goes to an open carry slot
    DROP_ITEM,  //prompts for equipment slot. Item goes to ground
    EXPUNGE_ITEM,   //prompts for equipment slot. Item is DESTROYED
    LIST_INVENTORY, //list PC inventory.
    LIST_EQUIPMENT, //list PC equipment.
    INSPECT_ITEM,   //prompts for equipment slot. Display item DESCRIPTION
    LOOK_AT_MONSTER,    //display monster description. Targetting mode similar to TELEPORT. selects a monster to look at with 't'; aborts with 'ESC'.
    CAST_SPELL,
    RANGED_ATTACK,
    PICKUP_ITEM,  //pick up item at current location
    NO_ACTION
} Action;

Action handle_input(int ch);

#endif