#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "../dungeon_related/dungeon.h" //updated file path

/**
 * This file handles the pathfinding algorithms for the monsters in our game.
 * We use a MinHeap to implement Dijkstra's algorithm for both tunneling and non-tunneling monsters.
 * The print_distance_map function prints 'X' for unreachable walkable cells in the non-tunneling map,
 * while the tunneling map leaves unreachable cells blank (helpful for debugging).
 */

//Define our silly value for infinity for dijkstra's algorithm
#define INF INT_MAX

//Node for our min-heap; stores x, y coordinates and distance from our PC.
typedef struct {
    int x, y, dist;
} Node;

//MinHeap structure for our priority queue
typedef struct {
    Node *nodes;
    int size;
    int capacity;
} MinHeap;

//create a new min-heap with a given capacity
MinHeap* create_min_heap(int capacity) {
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->nodes = (Node*)malloc(capacity * sizeof(Node));
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

//swap method for our min-heap
void swap(Node *a, Node *b) {
    Node temp = *a;
    *a = *b;
    *b = temp;
}

//heapify up to maintain the min-heap property.
void heapify_up(MinHeap *heap, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (heap->nodes[index].dist < heap->nodes[parent].dist) {
            swap(&heap->nodes[index], &heap->nodes[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

//heapify down to maintain the min-heap property.
void heapify_down(MinHeap *heap, int index) {
    int left, right, smallest;
    while (1) {
        left = 2 * index + 1;
        right = 2 * index + 2;
        smallest = index;

        if (left < heap->size && heap->nodes[left].dist < heap->nodes[smallest].dist)
            smallest = left;
        if (right < heap->size && heap->nodes[right].dist < heap->nodes[smallest].dist)
            smallest = right;
        if (smallest != index) {
            swap(&heap->nodes[index], &heap->nodes[smallest]);
            index = smallest;
        } else {
            break;
        }
    }
}

//Decrease the key (distance) of a node in the min-heap.
void decrease_key(MinHeap *heap, int x, int y, int new_dist) {
    for (int i = 0; i < heap->size; i++) {
        if (heap->nodes[i].x == x && heap->nodes[i].y == y) {
            if (new_dist < heap->nodes[i].dist) {
                heap->nodes[i].dist = new_dist;
                heapify_up(heap, i);
            }
            return;
        }
    }
}

//insert a new node into min-heap.
void insert(MinHeap *heap, int x, int y, int dist) {
    if (heap->size >= heap->capacity)
        return;
    heap->nodes[heap->size] = (Node){x, y, dist};
    heapify_up(heap, heap->size);
    heap->size++;
}

//Yoink the node with the smallest distance from our min-heap.
Node extract_min(MinHeap *heap) {
    Node min_node = heap->nodes[0];
    heap->nodes[0] = heap->nodes[--heap->size];
    heapify_down(heap, 0);
    return min_node;
}

//Chek if the min-heap is empty.
int is_empty(MinHeap *heap) {
    return heap->size == 0;
}

// general Dijkstra's algorithm for our pathfinding and code reuse.
// If tunneling is non-zero, calculates path for tunneling monsters;
// otherwise, for non-tunneling monsters.
void dijkstra_common(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py, int tunneling) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT);
    int in_heap[BOARD_HEIGHT][BOARD_WIDTH] = {0}; // Only used for tunneling

    //init distances to infinity.
    for (int y = 0; y < BOARD_HEIGHT; y++)
        for (int x = 0; x < BOARD_WIDTH; x++)
            dist[y][x] = INF;

    //starting point at the player's position.
    dist[py][px] = 0;
    insert(heap, px, py, 0);
    if (tunneling)
        in_heap[py][px] = 1;

    //8-directional movement offsets.
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    while (!is_empty(heap)) {
        Node current = extract_min(heap);
        int cx = current.x, cy = current.y, cd = current.dist;
        if (tunneling)
            in_heap[cy][cx] = 0;  //mark as no longer in the heap

        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            // Skip out-of-bounds cells.
            if (nx < 0 || ny < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT)
                continue;

            if (tunneling) {
                //for tunneling monsters, skip impassable cells
                if (d->dungeon[ny][nx].hardness == 255)
                    continue;

                //calculate movement cost based on the current cell's hardness.
                int hardness = d->dungeon[cy][cx].hardness;
                int move_cost = (hardness == 0) ? 1 : (1 + hardness / 85);
                int new_dist = cd + move_cost;

                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    if (!in_heap[ny][nx]) {
                        insert(heap, nx, ny, new_dist);
                        in_heap[ny][nx] = 1;
                    } else {
                        decrease_key(heap, nx, ny, new_dist);
                    }
                }
            } else {
                //for non-tunneling monsters, only traverse cells with zero hardness (floor, stairs, corridors)
                if (d->dungeon[ny][nx].hardness != 0)
                    continue;
                int new_dist = cd + 1;
                if (new_dist < dist[ny][nx]) {
                    dist[ny][nx] = new_dist;
                    insert(heap, nx, ny, new_dist);
                }
            }
        }
    }

    free(heap->nodes);
    free(heap);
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

    //print distance map for non-tunneling monsters
    printf("\nNon-Tunneling Distance Map:\n");
    print_distance_map(d, dist_non_tunneling, d->player.x, d->player.y, 1);

    //print distance map for tunneling monsters
    printf("\nTunneling Distance Map:\n");
    print_distance_map(d, dist_tunneling, d->player.x, d->player.y, 0);
}
