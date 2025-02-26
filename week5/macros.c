#include <stdio.h>

//we messing with a preprocessor
//this code will not compile -- not actually a valid C program

//value-type macros
#define DARRAY_DEFAULT_CAPACITY 10

int main(int argc, char *argv[])
{
    printf("%d\n", DARRAY_DEFAULT_CAPACITY);

    return 0;
}