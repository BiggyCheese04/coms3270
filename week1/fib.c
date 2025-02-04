#include <stdio.h>
#include <stdlib.h>

//example of recursion :s3

//unsigned is int 0 - 2^32
//THIS IS A TERRIBLE ALGORITHM LOL
unsigned fib(unsigned n)
{
    if (n <= 1) {
        return n; 
    }
    
    return fib(n - 1) + fib (n - 2);

    //functin definition doesnt happen until after closing "{", but compiler knows we called fib correctly
}

int main(int argc, char *argv[])
{
  printf("fib(%d): %d\n", atoi(argv[1]), fib(atoi(argv[1])));
  
  return 0;
}