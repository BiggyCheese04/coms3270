#include <cstdio>
#include <cstdlib>
#include <ctime>
#include "dungeon.h"

/**
 * This file handles the generation of our dungeon. 
 * We use a random number generator to place rooms, corridors, and stairs.
 * print_dungeon function prints the dungeon we generate. 
 */

 //static vars for max room dimensions; can be increased later to allow bigger rooms
static int max_room_width = 10;
static int max_room_height = 7;

/*
Initializes our 80x21 dungeon with empty spaces ' '.
*/
void board_setup(Dungeon *d) {
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            if (y == 0 || y == BOARD_HEIGHT - 1 || x == 0 || x == BOARD_WIDTH - 1) {
                d->dungeon[y][x].value = ' ';
                d->dungeon[y][x].hardness = 255;
            } else {
                d->dungeon[y][x].value = ' ';
                d->dungeon[y][x].hardness = (rand() % 254) + 1;
            }
        }
    }
}

/*
Method for checking if a room can be placed according to our specs
*/
int is_valid_room(Dungeon *d, int x, int y, int w, int h) {

    // Check if out of bounds
    if (x + w >= BOARD_WIDTH - 1 || y + h >= BOARD_HEIGHT - 1)
        return 0;

    //check if rooms overlap
    //also check fo rat least one space between rooms
    for (int i = y - 1; i <= y + h; i++) {
        for (int j = x - 1; j <= x + w; j++) {
            if (i >= 0 && j >= 0 && i < BOARD_HEIGHT && j < BOARD_WIDTH &&
                d->dungeon[i][j].value != ' ')
                return 0;
        }
    }
    return 1;
}

/*
Randomly place our 6 - 10 rooms
*/
void create_rooms(Dungeon *d) {
    int attempts = 0;
    d->current_room_count = 0;

    while (d->current_room_count < d->num_rooms && attempts < 2000) {
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;
        int x = (rand() % (BOARD_WIDTH - w - 2)) + 1;
        int y = (rand() % (BOARD_HEIGHT - h - 2)) + 1;

        //check if room is valid
        if (is_valid_room(d, x, y, w, h)) {

            //add new valid room struct to our array of rooms
            d->rooms[d->current_room_count].x = x;
            d->rooms[d->current_room_count].y = y;
            d->rooms[d->current_room_count].width = w;
            d->rooms[d->current_room_count].height = h;

            //carve by placing '.' in our area
            for (int i = y; i < y + h; i++) {
                for (int j = x; j < x + w; j++) {
                    d->dungeon[i][j].value = '.';
                    d->dungeon[i][j].hardness = 0;
                }
            }

            //allw bigger rooms after lacing 3 rooms
            d->current_room_count++;
            if (d->current_room_count >= 3) {
                max_room_width = 12;
                max_room_height = 8;
            }
        }
        attempts++;
    }
}

/*
Connect our rooms by generating corridors.
Corridors are currently straight vertical or horizontal.
*/
void create_corridors(Dungeon *d) {

    //start at 2nd room (index 1) until number of rooms placed.
    //Makes sure each room gets connected to previous room
    for (int i = 1; i < d->current_room_count; i++) {

        //find center x and y of previous room
        int x1 = d->rooms[i - 1].x + d->rooms[i - 1].width / 2;
        int y1 = d->rooms[i - 1].y + d->rooms[i - 1].height / 2;

        //find center x and y of current room
        int x2 = d->rooms[i].x + d->rooms[i].width / 2;
        int y2 = d->rooms[i].y + d->rooms[i].height / 2;
        

        //create HORIZONTAL corridor from prev room's center to
        //to current room's center
        while (x1 != x2) {

            //place corridor if curreont pos. empty only
            //prevents corridors inside rooms
            if (d->dungeon[y1][x1].value == ' ') {
                d->dungeon[y1][x1].value = '#';
                d->dungeon[y1][x1].hardness = 0;
            }
            x1 += (x2 > x1) ? 1 : -1;   // move x1 to right if x2 greater
                                        // move x1 to left if x2 smaller
        }

        //create VERTICAL corridor from prev room's center
        //to current room's center
        while (y1 != y2) {
            if (d->dungeon[y1][x1].value == ' ') {
                d->dungeon[y1][x1].value = '#';
                d->dungeon[y1][x1].hardness = 0;
            }
            y1 += (y2 > y1) ? 1 : -1;   // move y1 down if y2 greater
                                        // move y1 up if y2 smaller
        }
    }
}

// dungeon_generator.cpp (add just above create_stairs)

static void place_special_terrain(Dungeon *d)
{
    for (int y = 1; y < BOARD_HEIGHT-1; ++y) {
        for (int x = 1; x < BOARD_WIDTH-1; ++x) {
            Cell &c = d->dungeon[y][x];
            // only on floor/corridor
            if (c.hardness == 0 && (c.value == '.' || c.value == '#')) {
                int r = rand() % 1000;
                if (r < 10) {               // ~1%
                    c.type  = TERRAIN_LAVA;
                    c.value = '~';
                } else if (r < 15) {        // +0.5%
                    c.type  = TERRAIN_LAVA;
                    c.value = '~';
                } else if (r < 18) {        // +0.3%
                    c.type  = TERRAIN_LAVA;
                    c.value = '~';
                }
            }
        }
    }
}


/*
Randomly place between 1 and 2 up/down stairs in our rooms
*/
void create_stairs(Dungeon *d) {

    //randomly choose 1 or 2 upstairs and downstairs.
    d->num_up_stairs = 1 + rand() % 2;
    d->num_down_stairs = 1 + rand() % 2;
    for (int i = 0; i < d->num_up_stairs; i++) {
        int room_index = rand() % d->current_room_count;
        d->up_stairs[i].x = d->rooms[room_index].x + 1;
        d->up_stairs[i].y = d->rooms[room_index].y + 1;
        d->up_stairs[i].type = '<';
        d->dungeon[d->up_stairs[i].y][d->up_stairs[i].x].value = '<';
    }

    //place down stairs in a random room that does not already have an up stair
    for (int i = 0; i < d->num_down_stairs; i++) {
        int room_index;
        do {
            room_index = rand() % d->current_room_count;    //pick a random room to start
        } while (d->dungeon[d->rooms[room_index].y + 1][d->rooms[room_index].x + 1].value == '<');
        d->down_stairs[i].x = d->rooms[room_index].x + 1;
        d->down_stairs[i].y = d->rooms[room_index].y + 1;
        d->down_stairs[i].type = '>';
        d->dungeon[d->down_stairs[i].y][d->down_stairs[i].x].value = '>';
    }
}

/*
Place the player in top left corner of first room of the dungeon.
*/
void place_player(Dungeon *d) {
    if (d->current_room_count > 0) {
        d->player.x = d->rooms[0].x;
        d->player.y = d->rooms[0].y;
        d->player.speed = PC_SPEED;
        d->player.is_alive = true;

        //initialize player attributes
        d->player.prev_char = d->dungeon[d->player.y][d->player.x].value;
        d->dungeon[d->player.y][d->player.x].value = '@';
    }
}

void print_dungeon(Dungeon *d) {

    //print top border
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");

    //print dungone contents
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        printf("|");
        for (int x = 0; x < BOARD_WIDTH; x++) {
            putchar(d->dungeon[y][x].value);
        }
        printf("|\n");
    }

     //DEBUG - print player and monster positions
    // printf("PC: (%d, %d)\n", d->player.x, d->player.y);
    // for (int i = 0; i < d->num_monsters; i++) {
    //     printf("Monster %d: (%d, %d)\n", i, d->monsters[i].x, d->monsters[i].y);
    // }

    //print bottom border
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
}


/*
*Generate a new dungeon with random rooms and corridors
*/
void generate_dungeon(Dungeon *d, bool place_pc) {
    //d->destroyed = false; // ← mark that we haven’t freed everything yet
    d->clear(); // clear the dungeon before generating a new one
    srand(time(NULL));
    board_setup(d);

    //randomly choose the number of rooms for our dungeons; 
    //we use an aesthetic limit (MAX_GEN_ROOMS) so that our dungeon is not too cluttered
    d->num_rooms = (rand() % (MAX_GEN_ROOMS - MIN_ROOMS + 1)) + MIN_ROOMS;

    //allocate memory dynamically for rooms
    d->rooms = (Room*)malloc(d->num_rooms * sizeof(Room));
    if (!d->rooms) {
        perror("Failed to allocate memory for rooms");
        exit(1);
    }

    //for generated dungoens, allocate stair arrays with a small fixed size (1 or 2 stairs)
    d->num_up_stairs = 1 + rand() % 2;
    d->num_down_stairs = 1 + rand() % 2;

    //allocate memory for up stairs
    d->up_stairs = (Stair*)malloc(d->num_up_stairs * sizeof(Stair));
    if (!d->up_stairs) {
        perror("Failed to allocate memory for up stairs");
        exit(1);
    }

    //allocate memory for down stairs
    d->down_stairs = (Stair*)malloc(d->num_down_stairs * sizeof(Stair));
    if (!d->down_stairs) {
        perror("Failed to allocate memory for down stairs");
        exit(1);
    }

    create_rooms(d);
    create_corridors(d);
    place_special_terrain(d); // Add special terrain features
    create_stairs(d);

    if (place_pc)
        place_player(d);
    d->generated = 1;
}

/*
Free dynamically allocated memory for the dungeon structure.
*/
void destroy_dungeon(Dungeon *d) {

    d->clear(); // clear the dungeon before destroying it

    // if (d->monsters)    { free(d->monsters);    d->monsters    = nullptr; }
    // if (d->rooms)       { free(d->rooms);       d->rooms       = nullptr; }
    // if (d->up_stairs)   { free(d->up_stairs);   d->up_stairs   = nullptr; }
    // if (d->down_stairs) { free(d->down_stairs); d->down_stairs = nullptr; }
  
    // // Also clean up any items that were placed
    // for (auto i : d->items) {
    //   delete i;
    // }
    // d->items.clear();
  
    // d->num_rooms = 0;
    // d->num_up_stairs = 0;
    // d->num_down_stairs = 0;
    // d->current_room_count = 0;
    // d->generated = 0;
  
    // d->destroyed = true;   // ← mark that we’ve already freed everything
  }
