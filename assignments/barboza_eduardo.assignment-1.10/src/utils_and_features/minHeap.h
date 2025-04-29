#ifndef MINHEAP_H
#define MINHEAP_H

#include <cstdlib> // for malloc, free, rand
#include <cstdio> // for fprintf, perror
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

MinHeap* create_min_heap(int capacity, CompareFunc compare); //create a new min-heap with a given capacity
void swap(MinHeap *heap, int i, int j); //swap method for our min-heap
void heapify_up(MinHeap *heap, int index); //heapify up to maintain the min-heap property
void heapify_down(MinHeap *heap, int index); //heapify down to maintain the min-heap property
void insert(MinHeap *heap, void *data); //insert a new node into min-heap
void* extract_min(MinHeap *heap);  //Yoink the node with the smallest distance from our min-heap
int is_empty(MinHeap *heap); //Chek if the min-heap is empty
void destroy_min_heap(MinHeap *heap); //free dynamically allocated memory to prevent memory leak

/* EVENT QUEUE HELPER */
void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player);

#endif