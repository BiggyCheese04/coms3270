#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "dungeon.h"


/**
 * This file handles the pathfinding algorithms for the monsters in our game. 
 * We use a MinHeap to implement Dijkstra's algorithm for both tunneling and non-tunneling monsters.
 * We also have a print_distance_map function to print the distance maps we calculate. 
 * 
 * Current implementation has our MinHeap structure in this file, but we may want to move it to a separate header file to keep things nice and organized lol :p.
 */

// Define our silly value for infinity for dijkstra's algorithm
#define INF INT_MAX

//node structure for our min-heap
typedef struct {
    int x, y, dist;
} Node;

//MinHeap structure for our priority queue
typedef struct {
    Node *nodes;
    int size;
    int capacity;
} MinHeap;

// create a new min-heap with a given capacity
MinHeap* create_min_heap(int capacity) {
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->nodes = (Node*)malloc(capacity * sizeof(Node));
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

// a simple swap method for our min-heap
void swap(Node *a, Node *b) {
    Node temp = *a;
    *a = *b;
    *b = temp;
}

// heapify_up to maintain min-heap property
void heapify_up(MinHeap *heap, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (heap->nodes[index].dist < heap->nodes[parent].dist) {
            swap(&heap->nodes[index], &heap->nodes[parent]);
            index = parent;
        } else break;
    }
}

// heapify_down to maintain min-heap property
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
        } else break;
    }
}

// Decrease key of a node in the min-heap
// If node is not in the heap, do nothing
void decrease_key(MinHeap *heap, int x, int y, int new_dist) {
    for (int i = 0; i < heap->size; i++) {
        if (heap->nodes[i].x == x && heap->nodes[i].y == y) {
            if (new_dist < heap->nodes[i].dist) {
                heap->nodes[i].dist = new_dist;
                heapify_up(heap, i);  // Maintain heap property
            }
            return;
        }
    }
}

// Insert a new node into the min-heap
// If the heap is full, do nothing
// If the node is already in the heap, update its distance and re-heapify
// If the node is not in the heap, insert it and re-heapify
void insert(MinHeap *heap, int x, int y, int dist) {
    if (heap->size >= heap->capacity) return;
    heap->nodes[heap->size] = (Node){x, y, dist};
    heapify_up(heap, heap->size);
    heap->size++;
}

// Yoink out the minimum node from our min-heap
Node extract_min(MinHeap *heap) {
    Node min_node = heap->nodes[0];
    heap->nodes[0] = heap->nodes[--heap->size];
    heapify_down(heap, 0);
    return min_node;
}

// check if min-heap is empty
int is_empty(MinHeap *heap) {
    return heap->size == 0;
}

// Dijkstra's Algorithm for Non-Tunneling Monsters
void dijkstra_non_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT);
    
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            dist[i][j] = INF;
        }
    }
        
    
    dist[py][px] = 0;
    insert(heap, px, py, 0);

    // 8-directional movement offsets
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    // while heap not empty, extract min node and explore neighbors
    while (!is_empty(heap)) {
        Node current = extract_min(heap); //current node with the minimum distance
        int cx = current.x, cy = current.y, cd = current.dist; //current distance

        // explore all 8 neighbors
        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            // skip out-of-bounds or impassable cells
            if (nx >= 0 && ny >= 0 && nx < BOARD_WIDTH && ny < BOARD_HEIGHT) {
                if (d->dungeon[ny][nx].hardness == 0) {  //only consider non-tunneling cells
                    int new_dist = cd + 1;  //move cost = 1 for non-tunneling monsters
                    if (new_dist < dist[ny][nx]) {
                        dist[ny][nx] = new_dist;
                        insert(heap, nx, ny, new_dist);
                    }
                }
            }
        }
    }
    free(heap->nodes);
    free(heap);
}


// Dijkstra's Algorithm for Tunneling Monsters (this took a bit to debug)
void dijkstra_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT);
    int in_heap[BOARD_HEIGHT][BOARD_WIDTH] = {0}; // Tracks if (x,y) is in the heap

    // Initialize distances to infinity
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            dist[y][x] = INF;
        }
    }

    //start with player's position
    dist[py][px] = 0;
    insert(heap, px, py, 0);
    in_heap[py][px] = 1;

    // 8-directional movement offsets
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    while (!is_empty(heap)) {
        Node current = extract_min(heap);
        int cx = current.x, cy = current.y;
        in_heap[cy][cx] = 0; //flag as not in heap after extraction

        // explore all neighbors
        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            // Skip out-of-bounds or impassable cells
            if (nx < 0 || nx >= BOARD_WIDTH || ny < 0 || ny >= BOARD_HEIGHT) continue;
            if (d->dungeon[ny][nx].hardness == 255) continue;

            // Corrected line: Calculate movement cost based on CURRENT cell's hardness
            int hardness = d->dungeon[cy][cx].hardness;
            int move_cost = (hardness == 0) ? 1 : (1 + hardness / 85);
            int new_dist = current.dist + move_cost;

            // Update distance if a shorter path is found
            if (new_dist < dist[ny][nx]) {
                dist[ny][nx] = new_dist;

                if (!in_heap[ny][nx]) {
                    insert(heap, nx, ny, new_dist);
                    in_heap[ny][nx] = 1;
                } else {
                    decrease_key(heap, nx, ny, new_dist);
                }
            }
        }
    }

    free(heap->nodes);
    free(heap);
}

//print our requested distance map
void print_distance_map(int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (i == py && j == px) {
                printf("@");
            } else if (dist[i][j] == INF) {
                printf(" ");
            } else {
                printf("%d", dist[i][j] % 10);
            }
        }
        printf("\n");
    }
}


//run pathfinding for both tunneling and non-tunneling monsters
void run_pathfinding_methods(Dungeon *d) {
    //initialize distance maps for both monster types
    int dist_non_tunneling[BOARD_HEIGHT][BOARD_WIDTH];
    int dist_tunneling[BOARD_HEIGHT][BOARD_WIDTH];

    //Run pathfinding methods for non-tunneling and tunneling monsters
    dijkstra_non_tunneling(d, dist_non_tunneling, d->player.x, d->player.y);
    dijkstra_tunneling(d, dist_tunneling, d->player.x, d->player.y);

    //Print non-tunneling distance map
    printf("\nNon-Tunneling Distance Map:\n");
    print_distance_map(dist_non_tunneling, d->player.x, d->player.y);

    //Print tunneling distance map
    printf("\nTunneling Distance Map:\n");
    print_distance_map(dist_tunneling, d->player.x, d->player.y);
    
}
