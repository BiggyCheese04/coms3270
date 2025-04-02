#include <cstdio>
#include <cstdlib>
#include <limits.h>
#include "../dungeon_related/dungeon.h"
#include "minHeap.h"
#include "pathfinding.h"

int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];

void dijkstra_common(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int tunneling) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT, pathnode_compare);
    int in_heap[BOARD_HEIGHT][BOARD_WIDTH] = {0};
    for (int y = 0; y < BOARD_HEIGHT; y++)
        for (int x = 0; x < BOARD_WIDTH; x++)
            dist[y][x] = INF;
    dist[py][px] = 0;
    PathNode *startNode = (PathNode*)malloc(sizeof(PathNode));
    startNode->x = px;
    startNode->y = py;
    startNode->dist = 0;
    insert(heap, startNode);
    if (tunneling)
        in_heap[py][px] = 1;
    int dx[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[8] = {0, 0, -1, 1, -1, 1, -1, 1};
    while (!is_empty(heap)) {
        PathNode *current = (PathNode*)extract_min(heap);
        int cx = current->x, cy = current->y, cd = current->dist;
        free(current);
        if (tunneling)
            in_heap[cy][cx] = 0;
        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < 0 || ny < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT)
                continue;
            if (tunneling) {
                if (d->dungeon[ny][nx].hardness == 255)
                    continue;
                int hardness = d->dungeon[cy][cx].hardness;
                int move_cost = (hardness == 0) ? 1 : (1 + hardness / 85);
                int new_dist = cd + move_cost;
                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    if (!in_heap[ny][nx]) {
                        PathNode *node = (PathNode*)malloc(sizeof(PathNode));
                        node->x = nx;
                        node->y = ny;
                        node->dist = new_dist;
                        insert(heap, node);
                        in_heap[ny][nx] = 1;
                    } else {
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
                if (d->dungeon[ny][nx].hardness != 0)
                    continue;
                int new_dist = cd + 1;
                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    PathNode *node = (PathNode*)malloc(sizeof(PathNode));
                    node->x = nx;
                    node->y = ny;
                    node->dist = new_dist;
                    insert(heap, node);
                }
            }
        }
    }
    while (!is_empty(heap)) {
        PathNode *node = (PathNode*)extract_min(heap);
        free(node);
    }
    destroy_min_heap(heap);
}

void dijkstra_non_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    dijkstra_common(d, dist, px, py, 0);
}

void dijkstra_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    dijkstra_common(d, dist, px, py, 1);
}

void print_distance_map(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int mark_unreachable) {
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        printf("|");
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (i == py && j == px)
                printf("@");
            else if (dist[i][j] == INF) {
                if (mark_unreachable && d->dungeon[i][j].hardness == 0)
                    printf("X");
                else
                    printf(" ");
            } else {
                printf("%d", dist[i][j] % 10);
            }
        }
        printf("|\n");
    }
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
}

void run_pathfinding_methods(Dungeon *d) {
    int dist_non_tunneling[BOARD_HEIGHT][BOARD_WIDTH];
    int dist_tunneling[BOARD_HEIGHT][BOARD_WIDTH];
    dijkstra_non_tunneling(d, dist_non_tunneling, d->player.x, d->player.y);
    dijkstra_tunneling(d, dist_tunneling, d->player.x, d->player.y);
    // Uncomment the following lines for debugging:
    // printf("\nNon-Tunneling Distance Map:\n");
    // print_distance_map(d, dist_non_tunneling, d->player.x, d->player.y, 1);
    // printf("\nTunneling Distance Map:\n");
    // print_distance_map(d, dist_tunneling, d->player.x, d->player.y, 0);
}
