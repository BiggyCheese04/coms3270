#ifndef PATHFINDING_H
#define PATHFINDING_H

#include "../dungeon_related/dungeon.h"
#include <limits.h>

//Define our silly value for infinity for dijkstra's algorithm
#define INF INT_MAX

/* Global distance maps used for monster pathfinding */
extern int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
extern int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];

/*SILLY PATHFINDING METHOD DECLARATIONS*/
void dijkstra_common(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int tunneling);
void dijkstra_non_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py);
void dijkstra_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py);
void print_distance_map(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int mark_unreachable);
void run_pathfinding_methods(Dungeon *d);

#endif
