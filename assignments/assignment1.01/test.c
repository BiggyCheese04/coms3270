#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WIDTH 80
#define HEIGHT 21
#define MIN_ROOMS 6
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3
static int max_room_width = 10;
static int max_room_height = 7;


typedef struct {
    int x; //top left x-coord
    int y; //top left y-coord
    int width; //width of room
    int height; //height of room
} Room;

char dungeon[HEIGHT][WIDTH];    //our dungeon
Room rooms[MIN_ROOMS];  //might look at this for number of rooms later
int room_count = 0;

void init_dungeon() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            // Outer boundary is immutable rock, everything else starts as empty space
            dungeon[y][x] = (y == 0 || y == HEIGHT - 1 || x == 0 || x == WIDTH - 1) ? ' ' : ' ';
        }
    }
}


int is_valid_room(int x, int y, int w, int h) {
    if (x + w >= WIDTH - 1 || y + h >= HEIGHT - 1) return 0;
    for (int i = y - 1; i <= y + h; i++) {
        for (int j = x - 1; j <= x + w; j++) {
            if (i >= 0 && j >= 0 && i < HEIGHT && j < WIDTH && dungeon[i][j] != ' ') return 0;
        }
    }
    return 1;
}

void place_rooms() {
    int attempts = 0;
    room_count = 0;  // Reset room count before placement

    while (room_count < MIN_ROOMS && attempts < 2000) { // Increase max attempts
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;

        // Spread rooms out by biasing their placement toward empty areas
        int x = (rand() % (WIDTH - w - 2)) + 1;
        int y = (rand() % (HEIGHT - h - 2)) + 1;

        if (is_valid_room(x, y, w, h)) {
            rooms[room_count++] = (Room){x, y, w, h};

            for (int i = y; i < y + h; i++) {
                for (int j = x; j < x + w; j++) {
                    dungeon[i][j] = '.';
                }
            }

            // Once we place 3 rooms, allow larger room sizes
            if (room_count >= 3) {
                max_room_width = 12;
                max_room_height = 8;
            }
        }

        attempts++;
    }
}



void connect_rooms() {
    for (int i = 1; i < room_count; i++) {
        int x1 = rooms[i - 1].x + rooms[i - 1].width / 2;
        int y1 = rooms[i - 1].y + rooms[i - 1].height / 2;
        int x2 = rooms[i].x + rooms[i].width / 2;
        int y2 = rooms[i].y + rooms[i].height / 2;

        // First move horizontally
        while (x1 != x2) {
            if (dungeon[y1][x1] == ' ') dungeon[y1][x1] = '#'; // Only carve corridor in rock
            x1 += (x2 > x1) ? 1 : -1;
        }
        // Then move vertically
        while (y1 != y2) {
            if (dungeon[y1][x1] == ' ') dungeon[y1][x1] = '#'; // Only carve corridor in rock
            y1 += (y2 > y1) ? 1 : -1;
        }
    }
}

void place_stairs() {
    int up = rand() % room_count;
    int down = (up + rand() % (room_count - 1) + 1) % room_count;
    dungeon[rooms[up].y + 1][rooms[up].x + 1] = '<';
    dungeon[rooms[down].y + 1][rooms[down].x + 1] = '>';
}

void print_dungeon() {
    // Print top border (80 characters wide)
    printf("+");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");

    // Print dungeon with side borders (only 19 rows, from y=1 to y=19)
    for (int y = 1; y < HEIGHT - 1; y++) {  // Skip y=0 and y=20
        printf("|");  // Left border
        for (int x = 0; x < WIDTH; x++) {
            putchar(dungeon[y][x]);
        }
        printf("|\n");  // Right border
    }

    // Print bottom border (80 characters wide)
    printf("+");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");
}



int main() {
    srand(time(NULL));
    init_dungeon();
    place_rooms();
    connect_rooms();
    place_stairs();
    print_dungeon();
    return 0;
}
