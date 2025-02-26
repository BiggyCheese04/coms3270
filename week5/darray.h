#ifndef DARRAY_H
#define DARRAY_H

struct darray; //Forward declaration of darray structure
                // - tell sthe compoiler there exists a
                //struct darray; which will be fully defined elsewhere

typedef struct darray darray; //darray is a pointer to a darray structure
// - typedef allows us to use darray as a type name

int darray_init(darray **d, unsigned element_size);
int darray_destroy(darray *d);
int darray_append(darray *d, void *data);
int darray_at(darray *d, unsigned index, void *v);
int darray_pop(darray *d, void *v); // Remove last element from array and return it
                                          //in v; decrement size
int darray_remove(darray *d, unsigned i, void *v); //Remove element at index i; shift remaining elements
                                          //one position toward front of array
int darray_size(darray *d); // Get size of array

#endif