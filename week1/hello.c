#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

int main (int argc, char *argv[]) {

    //argc = argument count
    //argv = argument vector/array
    //atoi -- ascii to integer

    int i, j;

    if (argc == 1){ //if no args, print hello world
        printf("Hello World\n");
    } else {
        for (i = 1; i < argc; i++) {
            /*if (argument is a number) {
                print the number
                */
            if (isdigit(argv[i][0])) { //element at i; first "part of that element"
                printf("%d\n", atoi(argv[i]));
            }
            else {
            printf("Hello ");
            //printf("Hello %s!\n", argv[i]);
            //for (j = 0; argv[i][j] != '\0'; j++) //Not idiomatic C
            for (j = 0; argv[i][j]; j++) {
                printf("%c", argv[i][j]);
            }
            printf("!\n");
            }
        }
    }

    return 0;
}