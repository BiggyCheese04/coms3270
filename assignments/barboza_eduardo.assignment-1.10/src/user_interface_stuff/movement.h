// File: movement.h
#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "../dungeon_related/dungeon.h"

void move_pc(Dungeon *d, int dx, int dy);
void handle_stairs(Dungeon *d, int direction);

#endif