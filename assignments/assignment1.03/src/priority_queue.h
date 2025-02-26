#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

typedef struct {
    int x, y, dist;
} Node;

typedef struct {
    Node *nodes;
    int size;
    int capacity;
} MinHeap;



#endif
