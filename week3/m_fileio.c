#include <stdio.h>
#include <math.h>

typedef enum {
    operation_rt,
    operation_wt,
    operation_rb,
    operation_wb
} operation;

void usage(const char *s) {
    // Three files are opened by the runtime before main starts. These are stdin, stdout, stderr.
    fprintf(stderr, "Usage: %s [-rt|-wt|-rb|-wb]\n", s);
}

int main(int argc, char *argv[])
{
    operation op;
    int error;
    struct {
        int i;
        int j;
        double f;
    } in, out;
    FILE *f;

    (void) in;

    error = 0;

    out.i = 1;
    out.j = 65537;
    out.f = M_PI;

    if (argc == 2 && argv[1][0] == '-') {
        if (argv[1][1] == 'r') {
            if (argv[1][2] == 't') {
                op = operation_rt;
            } else if (argv[1][2] == 'b') {
                op = operation_rb;
            } else {
                error = 1;
            }
        }

        if (argv[1][1] == 'w') {
            if (argv[1][2] == 't') {
                op = operation_wt;
            } else if (argv[1][2] == 'b') {
                op = operation_wb;
            } else {
                error = 1;
            }
        }
    } else {
        error = 1;
    }

    if (error) {
        usage(argv[0]);

        return -1;
    }

    switch (op) {
        case operation_wt:
            f = fopen("textfile", "w"); // Could fail to open. Should check.
            fprintf(f, "%d\n%d\n%lf\n", out.i, out.j, out.f);
            break;
        case operation_rt:
            f = fopen("textfile", "r");
            fscanf(f, "%d\n%d\n%lf\n", &in.i, &in.j, &in.f);
            printf("%d\n%d\n%lf\n", in.i, in.j, in.f);
            break;
        case operation_wb:
            break;
        case operation_rb:
            break;

    };

    return 0;
}




// #include <stdio.h>
// #include <math.h>

// typedef enum {
//     operation_rt,
//     operation_wt,
//     operation_rb,
//     operation_wb
// } operation;

// void usage(const char *s){
//     //three files are opened by the runtime before main starts
//     //these are stdin, stdout, stderr
//     fprintf(stderr, "Usage: %s [-rt | -wt | -rd | -wb]\n", s);
// }

// int main(int argc, char *argv[]){
//     operation op;

//     int error = 0;

//     struct {
//         int i;
//         int j;
//         double f;
//     } in, out;

//     FILE *f;

//     (void) in; //suppress a warning ?

//     if (argc != 2 || argv[1][0] == '-'){
//         if (argv[1][1] == 'r') {
//             if (argv[1][2]== 't'){
//                 op = operation_rt;

//             } else if (argv[1][2]== 'b'){
//                 op = operation_rb;

//             } else {
//                 error = 1;
//             }
//         } else if (argv[1][1]== 'w'){
//             if (argv[1][2]== 't'){
//                 op = operation_wt;
//             } else if (argv[1][2]== 'b'){
//                 op = operation_wb;

//             } else {
//                 error = 1;
//             }
//         }


//     }

//     if (error) {
//             usage(argv[0]);

//             return -1;
//         }

//         switch (op) {
//         case operation_wt:
//             f = fopen("textfile", "w"); //could fail to open. Should check.
//             fprintf(f,  "%d\n%d\n%lf\n", out.i, out.j, out.f);
//             break;
//         case operation_rt:
//             break;
//         case operation_wb:
//             break;
//         case operation_rb:
//             break;

//     };

//     fclose(f);

//     return 0;
// }