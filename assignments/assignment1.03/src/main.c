#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "dungeon_related/dungeon.h" //updated file path
#include "utils_and_features/pathfinding.c" //updated file path

/**
 * Main entry point for our game. 
 * Handles saving and loading of dungeons (when specified), as well as generating new dungeons.
 * Also runs pathfinding algorithms for both tunneling and non-tunneling monsters.
 */
int main(int argc, char *argv[]) {
    Dungeon d = {0};
    int save = 0;
    int load = 0;

    //check command-line args
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save") == 0) {
            save = 1;
        } else if (strcmp(argv[i], "--load") == 0) {
            load = 1;
        }
    }

    //load or generate new dungeon
    if (load) {
        if (load_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to load dungeon; generating a new dungeon.\n");
            srand(time(NULL));
            generate_dungeon(&d);
        } else {
            printf("\nDungeon loaded successfully!\n");
        }
    } else {
        srand(time(NULL));
        generate_dungeon(&d);
    }

    //print our dungeon!
    print_dungeon(&d);

    //save dungeon if requested
    if (save) {
        if (save_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to save dungeon.\n");
        } else {
            printf("\nDungeon generated and saved successfully!:\n");
        }
    }

    //run pathfinding for both tunneling and non-tunneling monsters.
    //Also prints distance maps for both monster types
    run_pathfinding_methods(&d);
    

    //free dynamically allocated memory to prevent memory leak
    destroy_dungeon(&d);
    return 0;
}
