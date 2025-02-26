#include <stdio.h>

#include "darray.h"

int darray_resize(darray *a); // Forward declaration of darray_resize function
// - this function is defined in darray.c

int main (int argc, char *argv[])
{
    darray *d; //pointers always 8 bytes on a 64 bit machine
    int i;

    darray_init(&d, sizeof(int));

    darray_resize(d); // Resize the array to double its current capacity

    // Fill the array with 1000 integers
    for (i = 0; i < 1000; i++) {
        darray_append(d, &i);  // Append i to the array
    }

    darray_at(d, 10, &i); // Get the 10th element
    printf("10th element: %d\n", i);

    darray_at(d, 500, &i);
    printf("500th element: %d\n", i);

    darray_at(d, 999, &i); // Get the last element
    printf("999th element: %d\n", i);

    darray_remove(d, 500, &i); // Remove int at index 500
    darray_at(d, 500, &i);
    printf("500th element after removal: %d\n", i);
    darray_at(d, 998, &i);
    printf("999th element after removal: %d\n", i);

    return 0;
}