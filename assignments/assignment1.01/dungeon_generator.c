#include <stdlib.h>
#include <stdio.h>
#include <time.h> //for randomization seeding

//constants to simplify dungeon dimensions
#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6 //we're doing between 6 and 10 rooms 
#define MAX_ROOMS 10 
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

//static vars for max room dimensions; can be increased later to allow bigger rooms
static int max_room_width = 10;
static int max_room_height = 7;

//Room structure definition
//x and y correspond to top left coords of a room
typedef struct {
    int x, y, width, height;
} Room;

char dungeon[BOARD_HEIGHT][BOARD_WIDTH];
Room rooms[MAX_ROOMS]; //allow up to 10 rooms; might update to malloc to dynamically allocate memory?
int current_room_count = 0; //track how many rooms we've placed
int end_room_count; // our randomly determined room count

//initializes our 80x21 dungeon with empty spaces ' '.
void board_setup() {
    int y, x;

    for (x = 0; x < BOARD_WIDTH; x++) {
        for (y = 0; y < BOARD_HEIGHT; y++) {
            dungeon[x][y] = ' ';
        }
    }
}

//method for checking if a room can be placed according to our specs
int is_valid_room(int x, int y, int w, int h) {

    //check if room exceeds bounds
    if (x + w >= BOARD_WIDTH - 1 || y + h >= BOARD_HEIGHT -1) {
        return 0;
    }

    //check if rooms overlap
    //checks for at least one space between rooms
    int i, j;
    for (i = x - 1; i <= x + w; i++) {
        for (j = y - 1; j <= y + h; j++) {
            if (i >= 0 && j>= 0 && i < BOARD_WIDTH && j < BOARD_HEIGHT && dungeon[i][j] != ' ') {
                return 0;
            }
        }
    }

    return 1;
}

void create_rooms() {
    int attempts = 0;
    current_room_count = 0;

    //randomly choose between 6 and 10 rooms to end with
    end_room_count = (rand() % (MAX_ROOMS - MIN_ROOMS + 1)) + MIN_ROOMS; 

    while (current_room_count < end_room_count && attempts < 2000) {
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;
        int x = (rand() % (BOARD_WIDTH - w - 2)) + 1;
        int y = (rand() % (BOARD_HEIGHT - h - 2)) + 1;

        //check if room is valid
        if (is_valid_room (x, y, w, h)) {

            //add our valid room construct to our array of rooms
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

//generate our corridors to connect our rooms
//Corridors are currently straight vertical or horizontal
void create_corridors() {
    int i;
    for (i = 1; i < current_room_count; i++) {
        int x1 = rooms[i - 1].x + rooms[i - 1].width / 2;
        int y1 = rooms[i - 1].y + rooms[i - 1].height / 2;
        int x2 = rooms[i].x + rooms[i].width / 2;
        int y2 = rooms[i].y + rooms[i].height /2;

        while (x1 != x2) {
            if (dungeon[y1][x1] == ' ') {
                dungeon[y1][x1] = '#';

                if (x2 > x1) {
                    x1 += 1;
                } else {
                    x1 -= 1;
                }
            }
        }
        while (y1 != y2) {
            if (dungeon[y1][x1] == ' ') {
                dungeon[y1][x1] = '#';

                if (y2 > y1) {
                    y1 += 1;
                } else {
                    y1 -= 1;
                }
            }
        }
    }
}

//randomly place between 1 and 2 up/down stairs in our rooms
void create_stairs() {
    int num_up_stairs = 1 + rand() % 2;
    int num_down_stairs = 1 +rand() % 2;

    int i;

    //up stairs
    for (i = 0; i < num_up_stairs; i++) {
        int room_index = rand() % current_room_count;
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '<';
    }

    //down stairs
    for (i = 0; i < num_down_stairs; i++) {
        int room_index = rand() % current_room_count; //pick a random room to start

        //choose new room if already an up stair
        while (dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1 == '<']) {
            room_index = rand() % current_room_count;
        }
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '>';
    }
}

//prints the contents of our dungeon board + borders
void print_dungeon() {
    int x, y;

    //print top border
    printf("-");
    for (x = 0; x < BOARD_WIDTH; x++) {
        printf("-");
    }
    printf("-\n");

    //print contents of our dungeon
    for (x = 0; x < BOARD_WIDTH; x++) {
        printf("|");
        for (y = 1; y < BOARD_HEIGHT - 1; y++) {
            putchar(dungeon[x][y]);
        }
        printf("|\n");
    }

    //print bottom border
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) {
        printf("-");
    }
    printf("-\n");
}

int main() {
    srand(time(NULL));
    board_setup();
    create_rooms();
    create_corridors();
    create_stairs();
    print_dungeon();
    return 0;
}