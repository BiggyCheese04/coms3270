#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "../dungeon_related/dungeon.h" //updated file path
#include "minHeap.h"
#include "pathfinding.h"

/**
 * This file handles the pathfinding algorithms for the monsters in our game.
 * We use a MinHeap to implement Dijkstra's algorithm for both tunneling and non-tunneling monsters.
 * The print_distance_map function prints 'X' for unreachable walkable cells in the non-tunneling map,
 * while the tunneling map leaves unreachable cells blank (helpful for debugging).
 */

int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];


// general Dijkstra's algorithm for our pathfinding and code reuse.
// If tunneling is non-zero, calculates path for tunneling monsters;
// otherwise, for non-tunneling monsters.
void dijkstra_common(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int tunneling) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT, pathnode_compare);
    int in_heap[BOARD_HEIGHT][BOARD_WIDTH] = {0}; // Only used for tunneling

    // Initialize distances to INF
    for (int y = 0; y < BOARD_HEIGHT; y++)
        for (int x = 0; x < BOARD_WIDTH; x++)
            dist[y][x] = INF;

    // Starting point at player's position
    dist[py][px] = 0;
    PathNode *startNode = malloc(sizeof(PathNode));
    startNode->x = px;
    startNode->y = py;
    startNode->dist = 0;
    insert(heap, startNode);
    if (tunneling)
        in_heap[py][px] = 1;

    // 8-directional movement offsets
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    while (!is_empty(heap)) {
        PathNode *current = extract_min(heap);
        int cx = current->x, cy = current->y, cd = current->dist;
        free(current); // Free extracted node

        if (tunneling)
            in_heap[cy][cx] = 0;

        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            // Skip out-of-bounds
            if (nx < 0 || ny < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT)
                continue;

            if (tunneling) {
                // Tunneling monster logic
                if (d->dungeon[ny][nx].hardness == 255)
                    continue;

                int hardness = d->dungeon[cy][cx].hardness;
                int move_cost = (hardness == 0) ? 1 : (1 + hardness / 85);
                int new_dist = cd + move_cost;

                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    if (!in_heap[ny][nx]) {
                        PathNode *node = malloc(sizeof(PathNode));
                        node->x = nx;
                        node->y = ny;
                        node->dist = new_dist;
                        insert(heap, node);
                        in_heap[ny][nx] = 1;
                    } else {
                        // Decrease key by updating existing node
                        for (int j = 0; j < heap->size; j++) {
                            PathNode *node = (PathNode*)heap->nodes[j];
                            if (node->x == nx && node->y == ny) {
                                if (new_dist < node->dist) {
                                    node->dist = new_dist;
                                    heapify_up(heap, j);
                                }
                                break;
                            }
                        }
                    }
                }
            } else {
                // Non-tunneling logic
                if (d->dungeon[ny][nx].hardness != 0)
                    continue;
                int new_dist = cd + 1;
                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    PathNode *node = malloc(sizeof(PathNode));
                    node->x = nx;
                    node->y = ny;
                    node->dist = new_dist;
                    insert(heap, node);
                }
            }
        }
    }

    // Cleanup: Free any remaining nodes
    while (!is_empty(heap)) {
        PathNode *node = extract_min(heap);
        free(node);
    }
    destroy_min_heap(heap);
}

//call pathfinding for non-tunneling monsters.
void dijkstra_non_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    dijkstra_common(d, dist, px, py, 0);
}

//call pathfinding for tunneling monsters.
void dijkstra_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    dijkstra_common(d, dist, px, py, 1);
}

//print requested distance map.
//If mark_unreachable is non-zero, unreachable walkable cells (hardness 0) are marked with 'X'.
//-- used to mark X on unreachable cells in non-tunneling distance map.
//-- for non-walkable cells (rock, etc.) unreachable cells are blank.
void print_distance_map(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int mark_unreachable) {
    
    //print top border
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
    
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        printf("|");  //print left border
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (i == py && j == px) {
                printf("@");    //print player position
            } else if (dist[i][j] == INF) {
                if (mark_unreachable && d->dungeon[i][j].hardness == 0)
                    printf("X");    //mark unreachable walkable cells with 'X' in non-tunneling map
                else
                    printf(" ");    //leave unreachable non-walkable cells blank
            } else {
                printf("%d", dist[i][j] % 10);  //print last digit of distance
            }
        }
        printf("|\n");  //print right border
    }

    //print bottom border
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
}

//execute pathfinding for both tunneling and non-tunneling monsters.
void run_pathfinding_methods(Dungeon *d) {

    //initialize distance maps for both monster types
    int dist_non_tunneling[BOARD_HEIGHT][BOARD_WIDTH];
    int dist_tunneling[BOARD_HEIGHT][BOARD_WIDTH];

    //run pathfinding methods for both non-tunneling and tunneling monsters
    dijkstra_non_tunneling(d, dist_non_tunneling, d->player.x, d->player.y);
    dijkstra_tunneling(d, dist_tunneling, d->player.x, d->player.y);

    //COMMENT OUT FOR NOW
    //print distance map for non-tunneling monsters
    // printf("\nNon-Tunneling Distance Map:\n");
    // print_distance_map(d, dist_non_tunneling, d->player.x, d->player.y, 1);

    //COMMENT OUT FOR NOW
    //print distance map for tunneling monsters
    // printf("\nTunneling Distance Map:\n");
    // print_distance_map(d, dist_tunneling, d->player.x, d->player.y, 0);
}
