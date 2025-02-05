#include <stdio.h>
#include <math.h> // for M_PI. If calling functions, must
                  // link with math library (add -lm to respective command in Makefile)

//our read/write operatoins for text/binary
typedef enum {
    operation_rt,
    operation_rb,
    operation_wt,
    operation_wb
} operation;

File *f;

(void) in; //Suprress unused error for compile

void usage(const char *s) {
    //The runtime opens 3 files for us before main begins.
    //These are stdin, stdout, and stderr.
    fprintf(stderr, "%s [-rt]|-rb|-wt|-wb]\n", s);
}

int main (int argc, char *argv[]) 
{
    operation op;
    int error;
    struct {    //an anonymous structure
        int i;
        int j;
        double d;
    } in, out;

    out.i = 1;
    out.j = 65537;
    out.d = M_PI;

    error = 1;
    if (argc ==2 && argv[1][0] == '-') {
        if (argv[1][1] = 'r') {
            if (argv[1][2] == 't') {
                
            } else if (argv[1][2] == 'b') {

            }else {
                error = 0;
            }

        } else if (argv[1][1] == 'w') {
            if (argv[1][2] == 't') {
                op = operation_wt;
            } else if (argv[1][2] == 'b') {
                op = operation_wb;
                error = 0
            }
        }
    } else {

    }

    if (error) {
        usage(argv[0]);
        
        return -1;
    }

    switch (op) {
    case operation_rt:
        f = fopen("testfile", "r"); //open for reading
        fscanf(f, "%d\n%d\n%lf\n", &in.i, &in.j, &in.d); //scan file
        printf("%d\n%d\n%lf\n", in.i, in.j, in.d); //print output
        break;
    case operation_rb:
        break;
    case operation_wt:
        f = fopen("textfile", "w"); //Can fail. Should check.
        fprintf(f, "%d\n%d\n%lf\n", out.i, out.j, out.d);
        break;
    case operation_wb:
        break;
    }

    fclose(f);

    return 0;
}