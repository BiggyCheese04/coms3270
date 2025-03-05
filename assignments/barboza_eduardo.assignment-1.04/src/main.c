#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "dungeon_related/dungeon.h"
#include "utils_and_features/pathfinding.h"
#include "utils_and_features/minHeap.h"

int main(int argc, char *argv[]) {
    Dungeon d = {0};
    int save = 0;
    int load = 0;
    int num_monsters = 10;
    MinHeap *event_queue = NULL;

    // Parse command-line arguments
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

    // Initialize dungeon (load if requested, else generate new dungeon)
    if (load) {
        if (load_dungeon(&d) != 0) {
            fprintf(stderr, "Load failed, generating new dungeon\n");
            srand(time(NULL));
            generate_dungeon(&d);
        }
    } else {
        srand(time(NULL));
        generate_dungeon(&d);
    }

    // Initialize player
    d.player.speed = PC_SPEED;
    d.player.is_alive = true;

    // Setup monsters and compute initial pathfinding maps
    place_monsters(&d, num_monsters);
    run_pathfinding_methods(&d);  // initial pathfinding for monsters

    // Save dungeon if the --save flag was provided
    if (save) {
        if (save_dungeon(&d) != 0) {
            fprintf(stderr, "Failed to save dungeon.\n");
        }
    }

    // Create event queue
    event_queue = create_min_heap(1000, event_compare);
    
    // Schedule initial events for the PC and each monster
    schedule_next_event(event_queue, &d.player, 0, 1);
    for (int i = 0; i < d.num_monsters; i++) {
        schedule_next_event(event_queue, &d.monsters[i], 0, 0);
    }

    // Main game loop
while (!is_empty(event_queue) && d.player.is_alive && d.num_monsters > 0) {
    Event *e = extract_min(event_queue);
    
    if (e->type == ACTOR_PLAYER) {
        random_pc_movement(&d);
        run_pathfinding_methods(&d);
    } else {
        move_monster(&d, e->actor.monster);
    }

    // Redraw and pause after every event (PC or monster)
    print_dungeon(&d);
    usleep(250000);  // 250ms pause
    
    // Reschedule the next event
    if (e->type == ACTOR_PLAYER) {
        schedule_next_event(event_queue, e->actor.player, e->time, 1);
    } else {
        schedule_next_event(event_queue, e->actor.monster, e->time, 0);
    }

    check_game_status(&d);
    free(e);
}

    // Cleanup resources
    destroy_min_heap(event_queue);
    destroy_dungeon(&d);

    // Final game status output
    printf("\nGame Over - ");
    if (!d.player.is_alive) {
        printf("PC died!\n");
    } else {
        printf("Monsters remaining: %d\n", d.num_monsters);
    }
    
    return 0;
}
