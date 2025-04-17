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
    NO_ACTION
} Action;

Action handle_input(int ch);

#endif