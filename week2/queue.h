#ifndef QUEUE_H
#define QUEUE_H

//this is a Header file (.h extension)
//similar to interfaces but aren't as cool

//1. Similar to interfaces, only declares functions but does not implement them.
//2. Allows us to hide implementation from user
//3. not as strict with enforcing functions declared to be implemented
//      --> however, if we don't define teh functions in a .c, it'll still compile but we will get an error later

//PURPOSE OF .h FILES
/*
1. Function Declarations - declare function prototypes so they can be sued before being defined.
2. Macro definitions - define constants or inline functions using #define
3. Struct and Type Definitions - Declare struct, enum, and typedef types
4. Code reusability - allows multiple .c files to include the same declarations without redundancy
*/


typedef struct queue_node queue_node;

typedef struct queue_node {
    queue_node *next;
    int data;
} queue_node;

//typedef extant_type new_name;

typedef struct queue {
    queue_node *front;
    queue_node *back;
    int length;
} queue;

//interface for our methods to implement
int queue_init(struct queue *q);
int queue_destroy(struct queue *q);
int queue_enqueue(struct queue *q, int value);
int queue_dequeue(struct queue *q, int *value);
int queue_front(struct queue *q, int *value);
int queue_length(struct queue *q);
int queue_is_empty(struct queue *q);

#endif