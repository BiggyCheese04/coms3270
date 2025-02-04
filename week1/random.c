#include <stdlib.h> //rand
#include <stdio.h> //printf
#include <time.h> //system time

int main (int argc, char *argv[])
{

    //rand no. generators have set seed lol.
    //they start at same state at start of particular program

    srand(time(NULL)); //wanna call srand exactly once - beginning or end - never again
                        //if run again many times, just returns same thing.

    //printing random nums
    printf("%d\n", rand());
    printf("%d\n", rand());
    printf("%d\n", rand());
    printf("%d\n", rand());
    printf("%d\n", rand());

    //printing random letters
    printf("%c\n", 'a' + (rand() % 26));
    printf("%c\n", 'a' + (rand() % 26));
    printf("%c\n", 'a' + (rand() % 26));
    printf("%c\n", 'a' + (rand() % 26));
    printf("%c\n", 'a' + (rand() % 26));    //'a' starts off as int, so we do math with it,
                                            // then gets demoted to a char when printing


    return 0;
}