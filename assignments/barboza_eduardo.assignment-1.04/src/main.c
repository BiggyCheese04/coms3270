#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "dungeon_related/dungeon.h"
#include "utils_and_features/pathfinding.h"
#include "utils_and_features/minHeap.h"

/**
 * Main entry point for our game. 
 * Handles saving and loading of dungeons (when specified), as well as generating new dungeons.
 * Also runs pathfinding algorithms for both tunneling and non-tunneling monsters.
 */
int main(int argc, char *argv[]) {
    Dungeon d = {0};
    int save = 0;
    int load = 0;
    int num_monsters = 10;
    MinHeap *event_queue = NULL;

    //check command-line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save") == 0) {
            save = 1;
        } else if (strcmp(argv[i], "--load") == 0) {
            load = 1;
        } else if (strcmp(argv[i], "--nummon") == 0) {
            if (i + 1 < argc) {
                num_monsters = atoi(argv[i + 1]);
                num_monsters = (num_monsters < 1) ? 10 : num_monsters;
                i++;
            }
        }
    }

    //initialize dungeon (load if requested, else generate new dungeon)
    if (load) {
        if (load_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to load dungeon; generating a new dungeon\n");
            srand(time(NULL));  // Seed for new dungeon
            generate_dungeon(&d);
        } else {
            // Seed RNG AFTER successful load to randomize monster placements
            printf("\nDungeon loaded successfully!\n");
            printf("We also added some silly random monsters for testing :3\n");
            srand(time(NULL));
        }
    } else {
        srand(time(NULL));  // Seed for new dungeon
        generate_dungeon(&d);
    }

    // Initialize player
    d.player.speed = PC_SPEED;
    d.player.is_alive = true;

    // Setup monsters and compute initial pathfinding maps
    place_monsters(&d, num_monsters);
    run_pathfinding_methods(&d);  // initial pathfinding for monsters

    //print initial dungeon!
    print_dungeon(&d);

    // Save dungeon if the --save flag was provided
    if (save) {
        if (save_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to save dungeon.\n");
        }
    }

    //create event queue
    event_queue = create_min_heap(1000, event_compare);
    
    //schedule initial events for the PC and each monster
    schedule_next_event(event_queue, &d.player, 0, 1);
    for (int i = 0; i < d.num_monsters; i++) {
        schedule_next_event(event_queue, &d.monsters[i], 0, 0);
    }

    // GAME LOOP
    while (!is_empty(event_queue) && d.player.is_alive && d.num_monsters > 0) {
        Event *e = extract_min(event_queue);
        
        // Handle player and monster events
        if (e->type == ACTOR_PLAYER) {
            random_pc_movement(&d);
            run_pathfinding_methods(&d);
            
            // redraw and pause ONLY WHEN PC MOVES
            print_dungeon(&d);
            usleep(250000);  // 250ms pause
        } else {

            //MOVE MONSTER WITHOUT REDRAWING
            move_monster(&d, e->actor.monster);
        }

        // Reschedule the next event
        if (e->type == ACTOR_PLAYER) {
            schedule_next_event(event_queue, e->actor.player, e->time, 1);
        } else {
            schedule_next_event(event_queue, e->actor.monster, e->time, 0);
        }

        check_game_status(&d);
        free(e);
    }

    // print final state of dungeon
    print_dungeon(&d);
        
    //free dynamically allocated memory to prevent memory leak
    destroy_min_heap(event_queue);
    destroy_dungeon(&d);

    // game end status message
    if (!d.player.is_alive) {
        printf("\n  Y O U   D I E D  \n   Game Over! :'(\n");

    } else if (d.num_monsters <= 0) {
        printf("\nS U P R E M E     V I C T O R Y\n All monsters slain! :3\n");
    } else {
        printf("\n Game ended unexpectedly with %d monsters remaining\n", d.num_monsters);
    }
    
    return 0;
    
}
