#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "dungeon.h"

#define INF INT_MAX

// Priority queue node
typedef struct {
    int x, y, dist;
} Node;

// Min-heap (priority queue)
typedef struct {
    Node *nodes;
    int size;
    int capacity;
} MinHeap;

MinHeap* create_min_heap(int capacity) {
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->nodes = (Node*)malloc(capacity * sizeof(Node));
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

void swap(Node *a, Node *b) {
    Node temp = *a;
    *a = *b;
    *b = temp;
}

void heapify_up(MinHeap *heap, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (heap->nodes[index].dist < heap->nodes[parent].dist) {
            swap(&heap->nodes[index], &heap->nodes[parent]);
            index = parent;
        } else break;
    }
}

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

Node extract_min(MinHeap *heap) {
    Node min_node = heap->nodes[0];
    heap->nodes[0] = heap->nodes[--heap->size];
    heapify_down(heap, 0);
    return min_node;
}

int is_empty(MinHeap *heap) {
    return heap->size == 0;
}

// Dijkstra's Algorithm for Non-Tunneling Monsters
void dijkstra_non_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT);

    for (int i = 0; i < BOARD_HEIGHT; i++)
        for (int j = 0; j < BOARD_WIDTH; j++)
            dist[i][j] = INF;
    
    dist[py][px] = 0;
    insert(heap, px, py, 0);
    
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    while (!is_empty(heap)) {
        Node current = extract_min(heap);
        int cx = current.x, cy = current.y, cd = current.dist;
        
        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            
            if (nx >= 0 && ny >= 0 && nx < BOARD_WIDTH && ny < BOARD_HEIGHT && d->dungeon[ny][nx].hardness == 0) {
                if (dist[ny][nx] > cd + 1) {
                    dist[ny][nx] = cd + 1;
                    insert(heap, nx, ny, dist[ny][nx]);
                }
            }
        }
    }
    free(heap->nodes);
    free(heap);
}

//----------->DEBUGGING<-----------
// Dijkstra's Algorithm for Tunneling Monsters
void dijkstra_tunneling(Dungeon *d, int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
    MinHeap *heap = create_min_heap(BOARD_WIDTH * BOARD_HEIGHT);
    int in_heap[BOARD_HEIGHT][BOARD_WIDTH] = {0}; // Track if a node is in the heap

    // Initialize distances
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            dist[y][x] = INF;
        }
    }

    dist[py][px] = 0;
    insert(heap, px, py, 0);
    in_heap[py][px] = 1;

    // Movement directions: 8-way
    int dx[] = {-1, 1, 0, 0, -1, -1, 1, 1};
    int dy[] = {0, 0, -1, 1, -1, 1, -1, 1};

    while (!is_empty(heap)) {
        Node current = extract_min(heap);
        int cx = current.x, cy = current.y, cd = current.dist;
        in_heap[cy][cx] = 0; // Mark as processed

        for (int i = 0; i < 8; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (nx >= 0 && ny >= 0 && nx < BOARD_WIDTH && ny < BOARD_HEIGHT) {
                int hardness = d->dungeon[ny][nx].hardness;
                if (hardness == 255) continue; // Skip impassable walls

                int move_cost = (hardness == 0) ? 1 : (1 + hardness / 85);
                int new_dist = cd + move_cost;  // Correct cost calculation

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
    }

    free(heap->nodes);
    free(heap);
}

// Function to print the distance map
void print_non_tunneling_distance_map(int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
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

// Function to print tunneling distance map
void print_tunneling_distance_map(int dist[BOARD_HEIGHT][BOARD_WIDTH], int px, int py) {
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

// Run both pathfinding methods
void run_pathfinding(Dungeon *d) {
    int dist_non_tunneling[BOARD_HEIGHT][BOARD_WIDTH];
    int dist_tunneling[BOARD_HEIGHT][BOARD_WIDTH];

    dijkstra_non_tunneling(d, dist_non_tunneling, d->player.x, d->player.y);
    dijkstra_tunneling(d, dist_tunneling, d->player.x, d->player.y);

    printf("\nNon-Tunneling Distance Map:\n");
    print_non_tunneling_distance_map(dist_non_tunneling, d->player.x, d->player.y);

    printf("\nTunneling Distance Map:\n");
    print_tunneling_distance_map(dist_tunneling, d->player.x, d->player.y);
    
}
