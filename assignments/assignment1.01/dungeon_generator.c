#include <stdio.h>
#include <stdlib.h>
#include <time.h> //for randimization seeding

//constants for dungeon dimensions and other properties
#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6
#define MAX_ROOMS 10 //we're doing between 6 and 10 rooms
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

//static vars for max room dimensions; can be increased later to allow bigger rooms
static int max_room_width = 10;
static int max_room_height = 7;

//Room structure;
//x and y correspond to top left coords of a room
//also stores width and height of room
typedef struct {
    int x, y, width, height;
} Room;

char dungeon[BOARD_HEIGHT][BOARD_WIDTH]; //our dungeon board
Room rooms[MAX_ROOMS]; //allow up to 10 rooms; might update to malloc to dynamically allocate memory?
int current_room_count = 0; //track how many rooms we've placed
int target_room_count;  //our randomly determined room count

/*
Initializes our 80x21 dungeon with empty spaces ' '.
*/
void board_setup() {
    int y, x;
    for (y = 0; y < BOARD_HEIGHT; y++) {
        for (x = 0; x < BOARD_WIDTH; x++) {
            dungeon[y][x] = ' ';
        }
    }
}

/*
Method for checking if a room can be placed according to our specs
*/
int is_valid_room(int x, int y, int w, int h) {

    //check if out of bounds
    if (x + w >= BOARD_WIDTH - 1 || y + h >= BOARD_HEIGHT - 1) {
        return 0;
    }

    //check if rooms oerlap
    //also check for at least one space between rooms
    for (int i = y - 1; i <= y + h; i++) {
        for (int j = x - 1; j <= x + w; j++) {
            if (i >= 0 && j >= 0 && i < BOARD_HEIGHT && j < BOARD_WIDTH && dungeon[i][j] != ' ') {
                return 0;
            } 
        }
    }

    return 1;
}

/*
Randomly place our 6 - 10 rooms
*/
void create_rooms() {
    int attempts = 0;
    current_room_count = 0;

    //randomly choose between y and 10 rooms to end with
    target_room_count = (rand() % (MAX_ROOMS - MIN_ROOMS + 1)) + MIN_ROOMS;  // Random between 6-10

    while (current_room_count < target_room_count && attempts < 2000) { 
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;
        int x = (rand() % (BOARD_WIDTH - w - 2)) + 1;
        int y = (rand() % (BOARD_HEIGHT - h - 2)) + 1;

        //check if room is valid
        if (is_valid_room(x, y, w, h)) {

            //add a new valid room construct to our array of rooms
            rooms[current_room_count++] = (Room){x, y, w, h};

            //create our room by placing '.' in our area
            int i, j;
            for (i = y; i < y + h; i++) {
                for (j = x; j < x + w; j++) {
                    dungeon[i][j] = '.';
                }
            }

            //allow bigger rooms after placing 3 of them
            if (current_room_count >= 3) {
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
void create_corridors() {

    int i;

    //start at 2nd room (index 1) until number of roooms placed
    //Makes sure each room gets connected to previous room
    for (i = 1; i < current_room_count; i++) {

        //find center x and y of previous room
        int x1 = rooms[i - 1].x + rooms[i - 1].width / 2;
        int y1 = rooms[i - 1].y + rooms[i - 1].height / 2;
       
        //find center x and y of current room
        int x2 = rooms[i].x + rooms[i].width / 2;
        int y2 = rooms[i].y + rooms[i].height / 2;

        //create HORIZONTAL corridor from prev room's center to 
        //to current room's center
        while (x1 != x2) {
            //place corridor if current pos. empty only
            //prevents corridors inside rooms
            if (dungeon[y1][x1] == ' ') {
                dungeon[y1][x1] = '#';
            }
            
            if (x2 > x1) {
                x1 += 1; //move x1 to right if x2 greater
            } else {
                x1 -= 1; //move x1 to left if x2 smaller
            }
        }

        //create VERTICAL corridor from prev room's center
        //to current room's center.
        while (y1 != y2) {
            if (dungeon[y1][x1] == ' ') {
                dungeon[y1][x1] = '#';
            }
            
            if (y2 > y1) {
                y1 += 1; //move y1 down if y2 greater
            } else {
                y1 -= 1; //move y1 up if y2 smaller
            }
        }
    }
}

/*
Randomly place between 1 and 2 up/down stairs in our rooms
*/
void create_stairs() {
    int num_up_stairs = 1 + rand() % 2; // 1 or 2 up-stairs
    int num_down_stairs = 1 + rand() % 2; // 1 or 2 down-stairs
    
    int i;

    //up stairs
    for (i = 0; i < num_up_stairs; i++) {
        int room_index = rand() % current_room_count;
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '<';
    }

    //down stairs
    for (i = 0; i < num_down_stairs; i++) {
        int room_index = rand() % current_room_count; //pick a random room to start
        
        //choose new room if already an up stair present
        while (dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] == '<') {
            room_index = rand() % current_room_count; //keep picking a new room if there's already an up-stair
        }
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '>';
    }
}

/*
Prints the contents of our dungeon board + borders
*/
void print_dungeon() {
    int x, y;

    //print top border
    printf("-");
    for (x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");

    //print contents of our dungeon
    for (y = 1; y < BOARD_HEIGHT - 1; y++) {
        printf("|");
        for (x = 0; x < BOARD_WIDTH; x++) {
            putchar(dungeon[y][x]); //prints single char at given positions without formatting
        }
        printf("|\n");
    }

    //print bottom border
    printf("-");
    for (x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
}

int main (int argc, char *argv[]) {
    
    //seed our random no. generator
    srand(time(NULL));  
    
    //initialize our blank board
    board_setup();  
    
    //place our rooms
    create_rooms(); 

    //connect our placed rooms w/ corridors
    create_corridors(); 

    //randomly place our 1 or 2 up/down stairs in rooms
    create_stairs();

    //print our generated dungeon! :3
    print_dungeon();
    return 0;
}
