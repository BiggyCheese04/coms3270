#ifndef MINHEAP_H
#define MINHEAP_H

#include <stdlib.h>
#include <stdbool.h>

// Comparison function pointer type
typedef int (*CompareFunc)(const void*, const void*);

// MinHeap structure for our priority queue
typedef struct {
    void **nodes;       // Array of void pointers to data
    int size;
    int capacity;
    CompareFunc compare; // Comparison function
} MinHeap;

MinHeap* create_min_heap(int capacity, CompareFunc compare);
void swap(MinHeap *heap, int i, int j);
void heapify_up(MinHeap *heap, int index);
void heapify_down(MinHeap *heap, int index);
void insert(MinHeap *heap, void *data);
void* extract_min(MinHeap *heap);
int is_empty(MinHeap *heap);
void destroy_min_heap(MinHeap *heap);
/* EVENT QUEUE HELPER */
void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player);

#endif