#include <stdlib.h> //looks in our system


#include "queue.h" //include something we made ourselves
                    //looks wherever compiler is run


int queue_init(struct queue *q){
    //q->front = q->back = NULL; //front and back get null
   // q->front = q->back = (void *)1; //front and back get null
    q->length = 0; //length of 0
    
    return 0; //always return 0 for success since this particular implementation cannot fail
}

int queue_destroy(struct queue *q) {
    //int value;

    /*
    LAZY WAY. WORKS BUT IS COSTLY
    while (!queue_dequeu(q, &value)) //while can remove stuff, keep removing stuff
        ;
    return 0;
    */

    struct queue_node *tmp;

    //while 
    while ((tmp = q->front)) { //need extra pair of parenths to suppress a warning
        q->front = q->front->next;  //move front next thing
        free(tmp);
    }

    q->back = NULL;
    q->length = 0;

    return 0;
}

int queue_enqueue(struct queue *q, int value) {
    struct queue_node *tmp;

    if (!(tmp = malloc(sizeof (*tmp)))) {   //WHAT DOES THIS DO EXACTLY?
        return -1;
    }

    //need to dynamically allocate our node
    tmp = malloc(sizeof (*tmp)); //idiom is sizeof (* whatever is our identifier)

    tmp->data = value;  //put our value in our tmp node

    if (!q->front) { //if q->front is NULL
        q->front = q->back = tmp;   //becomes current front and back
    } else { //insert at tail
        q->back->next = tmp; //q's back's next node is now tmp
        q->back = tmp; //tmp is our new back node -- back points to tmp
    }
    
    tmp->next = NULL; //makes sure our back item (tmp) points to NULL

    q->length++; //we've added our node; increment length var. of our queue
    return 0;
}

int queue_dequeue(struct queue *q, int *value) {

    struct queue_node *tmp;

    if (!q->front) { //if there's nothing at the front
        return -1;
    }

    *value = q->front->data;    //copy value of first element

    tmp = q->front;
    q->front = q->front->next; //front becomes front's next node
    free(tmp);

    if (!q->front) {    //if front pointer null, queue empty so back must be null
        q->back = NULL;
    }

    q->length--;    //decrement length

    return 0;
}

int queue_front(struct queue *q, int *value) {

    if (!q->front) {    //if empty
        //empty
        return -1;
    }

    *value = q->back->data; //puth value at front in our value pointer

    return 0;
}

int queue_length(struct queue *q) {
    return q->length;
}

int queue_is_empty(struct queue *q) {
    return !q->front;
}