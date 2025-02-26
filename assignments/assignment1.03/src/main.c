#include <stdio.h>
#include <string.h>
#include "dungeon.h"
#include <time.h>
#include <stdlib.h>
#include "pathfinding.c"

int main(int argc, char *argv[]) 
{
    Dungeon d;
    int save = 0;
    int load = 0;

    // Check command-line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save") == 0) {
            save = 1;
        } else if (strcmp(argv[i], "--load") == 0) {
            load = 1;
        }
    }

    // Load or generate dungeon
    if (load) {
        if (load_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to load dungeon; generating a new dungeon.\n");
            srand(time(NULL));
            generate_dungeon(&d);
        } else {
            printf("Dungeon loaded successfully! :3\n");
        }
    } else {
        srand(time(NULL));
        generate_dungeon(&d);
    }

    //Print regular dungeon
    print_dungeon(&d);

    // Save dungeon if requested
    if (save) {
        if (save_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to save dungeon.\n");
        } else {
            printf("Dungeon successfully saved.\n");
        }
    }

    run_pathfinding(&d);

    return 0;
}
