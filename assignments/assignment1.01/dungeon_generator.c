#include <stdlib.h>
#include <stdio.h>
#include <time.h> //for randomization seeding

#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

void board_setup();
void create_rooms();
void connect_rooms();
void place_stairs();

int main (int argc, char*argv[]) {
    
    srand(time(NULL));
    initialize_dungeon();
    create_rooms();
    connect_rooms();
    place_stairs();

    return 0;
}

void board_setup() {
    int y, x;

    for (int y = 0; y < BOARD_HEIGHT; y++) {
        
    }
}