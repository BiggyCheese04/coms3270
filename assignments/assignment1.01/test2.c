#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WIDTH 80
#define HEIGHT 21
#define MIN_ROOMS 6
#define MAX_ROOMS 10  // Allows up to 10 rooms
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

static int max_room_width = 10;
static int max_room_height = 7;

typedef struct {
    int x, y, width, height;
} Room;

char dungeon[HEIGHT][WIDTH];
Room rooms[MAX_ROOMS];  // Allow up to 10 rooms
int room_count = 0;
int target_room_count;  // Number of rooms for this dungeon instance

void init_dungeon() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            dungeon[y][x] = ' ';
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
    room_count = 0;
    target_room_count = (rand() % (MAX_ROOMS - MIN_ROOMS + 1)) + MIN_ROOMS;  // Random between 6-10

    while (room_count < target_room_count && attempts < 2000) { 
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;
        int x = (rand() % (WIDTH - w - 2)) + 1;
        int y = (rand() % (HEIGHT - h - 2)) + 1;

        if (is_valid_room(x, y, w, h)) {
            rooms[room_count++] = (Room){x, y, w, h};

            for (int i = y; i < y + h; i++) {
                for (int j = x; j < x + w; j++) {
                    dungeon[i][j] = '.';
                }
            }

            if (room_count >= 3) {  // Allow larger rooms after placing 3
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

        while (x1 != x2) {
            if (dungeon[y1][x1] == ' ') dungeon[y1][x1] = '#';
            x1 += (x2 > x1) ? 1 : -1;
        }
        while (y1 != y2) {
            if (dungeon[y1][x1] == ' ') dungeon[y1][x1] = '#';
            y1 += (y2 > y1) ? 1 : -1;
        }
    }
}



void place_stairs() {
    int num_up_stairs = 1 + rand() % 2;   // 1 or 2 up-stairs
    int num_down_stairs = 1 + rand() % 2; // 1 or 2 down-stairs
    
    // Place up-stairs
    for (int i = 0; i < num_up_stairs; i++) {
        int room_index = rand() % room_count;
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '<';
    }

    // Place down-stairs
    for (int i = 0; i < num_down_stairs; i++) {
        int room_index = rand() % room_count;  // Start with a random room

        while (dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] == '<') {
            room_index = rand() % room_count;  // Keep picking a new room if there's already an up-stair
        }
        dungeon[rooms[room_index].y + 1][rooms[room_index].x + 1] = '>';
    }
}


void print_dungeon() {
    printf("-");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("-\n");

    for (int y = 1; y < HEIGHT - 1; y++) {
        printf("|");
        for (int x = 0; x < WIDTH; x++) {
            putchar(dungeon[y][x]);
        }
        printf("|\n");
    }

    printf("-");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("-\n");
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
