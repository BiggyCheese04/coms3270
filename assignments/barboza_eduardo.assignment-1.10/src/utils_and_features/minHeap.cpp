#include "minHeap.h"
#include <cstdio>
#include <cstdlib>

// Create a new min-heap with a given capacity
MinHeap* create_min_heap(int capacity, CompareFunc compare) {
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->nodes = (void**)malloc(capacity * sizeof(void*));
    heap->size = 0;
    heap->capacity = capacity;
    heap->compare = compare;
    return heap;
}

// Swap method for our min-heap
void swap(MinHeap *heap, int i, int j) {
    void *temp = heap->nodes[i];
    heap->nodes[i] = heap->nodes[j];
    heap->nodes[j] = temp;
}

// Heapify up to maintain the min-heap property
void heapify_up(MinHeap *heap, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (heap->compare(heap->nodes[index], heap->nodes[parent]) < 0) {
            swap(heap, index, parent);
            index = parent;
        } else {
            break;
        }
    }
}

// Heapify down to maintain the min-heap property
void heapify_down(MinHeap *heap, int index) {
    int left, right, smallest;
    while (1) {
        left = 2 * index + 1;
        right = 2 * index + 2;
        smallest = index;
        if (left < heap->size && heap->compare(heap->nodes[left], heap->nodes[smallest]) < 0)
            smallest = left;
        if (right < heap->size && heap->compare(heap->nodes[right], heap->nodes[smallest]) < 0)
            smallest = right;
        if (smallest != index) {
            swap(heap, index, smallest);
            index = smallest;
        } else {
            break;
        }
    }
}

// Insert a new node into min-heap
void insert(MinHeap *heap, void *data) {
    if (heap->size >= heap->capacity) {
        fprintf(stderr, "Heap is full\n");
        return;
    }
    heap->nodes[heap->size] = data;
    heapify_up(heap, heap->size);
    heap->size++;
}

// Yoink the node with the smallest distance from our min-heap
void* extract_min(MinHeap *heap) {
    if (heap->size == 0) return nullptr;
    void *min_node = heap->nodes[0];
    heap->nodes[0] = heap->nodes[--heap->size];
    heapify_down(heap, 0);
    return min_node;
}

// Check if the min-heap is empty
int is_empty(MinHeap *heap) {
    return heap->size == 0;
}

// Free dynamically allocated memory to prevent memory leak
void destroy_min_heap(MinHeap *heap) {
    free(heap->nodes);
    free(heap);
}
