#include <stdlib.h> //for malloc, free, realloc
#include <string.h> //for memcpy, memmove

#include "darray.h" //for darray.h

#define DARRAY_DEFAULT_CAPACITY 10 //macro -- defines a constant

// Dynamic array structure
struct darray{
    char *a;
    unsigned size;
    unsigned capacity;
    unsigned element_size;
};

// Resize the array to double its current capacity
// This function is called when the array is full.
// Static signals that it is only used in this file
// --other files cannot call this function directly
static int darray_resize(darray *d)
{
    char *tmp;

    if (!(tmp = realloc(d->a, d->capacity * 2))) {
        return -1; // Memory allocation failed
    }

    d->a = tmp;
    d->capacity *= 2;

    return 0; // Success
}

int darray_init(darray **d, unsigned element_size)
{
    //used ( *d) to dereference the pointer to the pointer
    //--takes care of operator precedence
    if (!(*d = malloc(sizeof (**d))) ||
        !((*d)->a = malloc(element_size * DARRAY_DEFAULT_CAPACITY))) {
        return -1; // Memory allocation failed
    }

    (*d)->capacity = DARRAY_DEFAULT_CAPACITY;
    (*d)->size = 0;
    (*d)->element_size = element_size;

    return 0;
}

int darray_destroy(darray *d)
{
    free(d->a); // Free the array memory
    free(d);    // Free the darray structure memory
  
    return 0; // Success
}

int darray_append(darray *d, void *data)
{
    if (d->size == d->capacity && !darray_resize(d)) {
        return -1; // Resize failed
    }

    // Wrong: d->a[d->size] = *data;

    // Correct: Copy data to the end of the array
    //d->a is a char array, so we need to multiply size by element_size
    memcpy(d->a + (d->size * d->element_size), data, d->element_size);
    d->size++;

    return 0; // Success
}

int darray_at(darray *d, unsigned index, void *v)
{
    if (index >= d->size) {
        return -1; // Index out of bounds
    }
    
    //destination is v, source is d->a, d->a is a char array
    //d->a is a char array, so we need to multiply index by element_size
    memcpy(v, d->a + (index * d->element_size), d->element_size);
    return 0; // Success
}

int darray_pop(darray *d, void *v)
{
    if (!d->size) {
        return -1; // Empty array
    }

    d->size--;//decrement size

    memcpy(v, d->a + (d->size * d->element_size), d->element_size);
    return 0; // Success
}

int darray_remove(darray *d, unsigned i, void *v)
{
    if (!d->size || i >= d->size) {
        return -1; // Index out of bounds
    }


    // Copy the element to be removed into v
    //d->a is a char array, so we need to multiply index by element_size
    memcpy(v, d->a + (i * d->element_size), d->element_size);

    // Shift elements to the left
    memmove(d->a + (i * d->element_size),           //memmove because memcpy may not be used when
            d->a + ((i + 1) * d->element_size),     //src and dst overlap.
            d->element_size * (d->size - i - 1));

    
    d->size--; // Decrement size
    return 0; // Success
}


// Get the size of the array
// This function is called to get the number of elements in the array
int darray_size(darray *d)
{
    return d->size;
}