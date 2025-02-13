#include <stdio.h>

/*
    There are 2 common ways you'llcreate statically allocated strings:
    
    1. char a[] = "Foo"; // a string array; compiler copies literal into
                         //array. Array is mutable
                            - we can change our "Foo" to, say, "Bust"
    2. char *p = "Bar"; //a pointer to a string literal. The pointer
                        //can be pointed elsewhere (it is mutable), 
                        //but the literal is immutable!
                            - we can't change our "Bar"
    
    All strings in C are terminated by a NULL byte (\'0').
    When using a string literal, the compiler automatically adds
    this byte for us at the end of the string.

    You can have a char array that is not a string. If there's 
    not terminating NULL, it is not a string, and it's an error to use
    string functions on it.
*/

//our method for comparing strings
int strcomp3270(const char *s1, const char *s2)
{
    int i;

    //from i = o, while s1 (or s2) not null and s1[i] equals s2[i]
    for (i = 0; s1[i] && s1[i] == s2[i]; i++)
        ;   //empty for loop; good practice to place ';' where body would be

    return s1[i] - s2[i];
}

//
int strcomp3270_idomatic(const char *s1, const char *s2)
{
    //while value s1 not null and value s1 == value s2
    while (*s1 && *s1 == *s2) {
        s1++;   //move to next spot
        s2++;   //move to next spot
    }

    return s1 - s2;
}

//our method for comparing string length
int strlen3270(const char *s)
{
    int i;

    for (i = 0; s[i]; i++)
        ;

    return i;
}

char *strcpy3270(char *dst, const char *src)
{
    int i;

    for (i = 0; (dst[i] = src[i]); i++)
        ;

    return dst;
}

int main (int argc, char *argv[]) 
{
    char a[] = "Hello";
    char b[] = "Goodbye";
    char *c = "Hello";

    //printf("%d\t%d\n", strcomp3270(a, b), strcomp3270(a, c));     --NOT WORKING PROPERLY??
    printf("%d\t%d\n", strcomp3270_idomatic(a, b), strcomp3270(a, c));
    b[0] = 'H';
    printf("%d\t%d\n", strcomp3270(a, b), strcomp3270(a, c));
    //c[0] = 'J'; //not happy with this; tring to change a string literal
    printf("%d\t%d\n", strcomp3270(a, b), strcomp3270(a, c));
    strcpy3270(b, a);
    printf("%s\n", b);
    printf("%s\n", b + strlen3270(b) + 1); //valid and well defined -- gets us to the empty bit "e"

    return 0;
}