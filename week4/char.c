#include <stdio.h>
#include <ctype.h>
/*
This example is to show us that chars ar ints!
*/

char *words[] = {
    "alex",
    "banana",
    "car",
    "door",
    "elephant",
    "frojo",
    "gold",
    "horse",
    "idiomatic",
    "jump",
    "kernel",
    "linux",
    "mouse",
    "no",
    "octopus",
    "parser",
    "quartz",
    "ready",
    "stalagmite",
    "torvalds",
    "unc",
    "variable",
    "wow",
    "x-ray",
    "yoga",
    "zowee"
};

int main(int argc, char *argv[])
{
    char c;

    c = argv[1][0]; //letter is first char of first param

    printf("%c is for %s!\n", c, words[tolower(c) - 'a']);    //

    return 0;
}