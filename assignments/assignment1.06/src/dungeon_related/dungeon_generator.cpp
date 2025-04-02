#include <cstdio>
#include <cstdlib>
#include <ctime>
#include "dungeon.h"

// Static vars for maximum room dimensions.
static int max_room_width = 10;
static int max_room_height = 7;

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

int is_valid_room(Dungeon *d, int x, int y, int w, int h) {
    if (x + w >= BOARD_WIDTH - 1 || y + h >= BOARD_HEIGHT - 1)
        return 0;
    for (int i = y - 1; i <= y + h; i++) {
        for (int j = x - 1; j <= x + w; j++) {
            if (i >= 0 && j >= 0 && i < BOARD_HEIGHT && j < BOARD_WIDTH &&
                d->dungeon[i][j].value != ' ')
                return 0;
        }
    }
    return 1;
}

void create_rooms(Dungeon *d) {
    int attempts = 0;
    d->current_room_count = 0;
    while (d->current_room_count < d->num_rooms && attempts < 2000) {
        int w = (rand() % (max_room_width - MIN_ROOM_WIDTH + 1)) + MIN_ROOM_WIDTH;
        int h = (rand() % (max_room_height - MIN_ROOM_HEIGHT + 1)) + MIN_ROOM_HEIGHT;
        int x = (rand() % (BOARD_WIDTH - w - 2)) + 1;
        int y = (rand() % (BOARD_HEIGHT - h - 2)) + 1;
        if (is_valid_room(d, x, y, w, h)) {
            d->rooms[d->current_room_count].x = x;
            d->rooms[d->current_room_count].y = y;
            d->rooms[d->current_room_count].width = w;
            d->rooms[d->current_room_count].height = h;
            for (int i = y; i < y + h; i++) {
                for (int j = x; j < x + w; j++) {
                    d->dungeon[i][j].value = '.';
                    d->dungeon[i][j].hardness = 0;
                }
            }
            d->current_room_count++;
            if (d->current_room_count >= 3) {
                max_room_width = 12;
                max_room_height = 8;
            }
        }
        attempts++;
    }
}

void create_corridors(Dungeon *d) {
    for (int i = 1; i < d->current_room_count; i++) {
        int x1 = d->rooms[i - 1].x + d->rooms[i - 1].width / 2;
        int y1 = d->rooms[i - 1].y + d->rooms[i - 1].height / 2;
        int x2 = d->rooms[i].x + d->rooms[i].width / 2;
        int y2 = d->rooms[i].y + d->rooms[i].height / 2;
        while (x1 != x2) {
            if (d->dungeon[y1][x1].value == ' ') {
                d->dungeon[y1][x1].value = '#';
                d->dungeon[y1][x1].hardness = 0;
            }
            x1 += (x2 > x1) ? 1 : -1;
        }
        while (y1 != y2) {
            if (d->dungeon[y1][x1].value == ' ') {
                d->dungeon[y1][x1].value = '#';
                d->dungeon[y1][x1].hardness = 0;
            }
            y1 += (y2 > y1) ? 1 : -1;
        }
    }
}

void create_stairs(Dungeon *d) {
    d->num_up_stairs = 1 + rand() % 2;
    d->num_down_stairs = 1 + rand() % 2;
    for (int i = 0; i < d->num_up_stairs; i++) {
        int room_index = rand() % d->current_room_count;
        d->up_stairs[i].x = d->rooms[room_index].x + 1;
        d->up_stairs[i].y = d->rooms[room_index].y + 1;
        d->up_stairs[i].type = '<';
        d->dungeon[d->up_stairs[i].y][d->up_stairs[i].x].value = '<';
    }
    for (int i = 0; i < d->num_down_stairs; i++) {
        int room_index;
        do {
            room_index = rand() % d->current_room_count;
        } while (d->dungeon[d->rooms[room_index].y + 1][d->rooms[room_index].x + 1].value == '<');
        d->down_stairs[i].x = d->rooms[room_index].x + 1;
        d->down_stairs[i].y = d->rooms[room_index].y + 1;
        d->down_stairs[i].type = '>';
        d->dungeon[d->down_stairs[i].y][d->down_stairs[i].x].value = '>';
    }
}

void place_player(Dungeon *d) {
    if (d->current_room_count > 0) {
        d->player.x = d->rooms[0].x;
        d->player.y = d->rooms[0].y;
        d->player.speed = PC_SPEED;
        d->player.is_alive = true;
        d->player.prev_char = d->dungeon[d->player.y][d->player.x].value;
        d->dungeon[d->player.y][d->player.x].value = '@';
    }
}

void print_dungeon(Dungeon *d) {
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        printf("|");
        for (int x = 0; x < BOARD_WIDTH; x++) {
            putchar(d->dungeon[y][x].value);
        }
        printf("|\n");
    }
    printf("-");
    for (int x = 0; x < BOARD_WIDTH; x++) printf("-");
    printf("-\n");
}

void generate_dungeon(Dungeon *d, bool place_pc) {
    srand(time(NULL));
    board_setup(d);
    d->num_rooms = (rand() % (MAX_GEN_ROOMS - MIN_ROOMS + 1)) + MIN_ROOMS;
    d->rooms = (Room*)malloc(d->num_rooms * sizeof(Room));
    if (!d->rooms) {
        perror("Failed to allocate memory for rooms");
        exit(1);
    }
    d->num_up_stairs = 1 + rand() % 2;
    d->num_down_stairs = 1 + rand() % 2;
    d->up_stairs = (Stair*)malloc(d->num_up_stairs * sizeof(Stair));
    if (!d->up_stairs) {
        perror("Failed to allocate memory for up stairs");
        exit(1);
    }
    d->down_stairs = (Stair*)malloc(d->num_down_stairs * sizeof(Stair));
    if (!d->down_stairs) {
        perror("Failed to allocate memory for down stairs");
        exit(1);
    }
    create_rooms(d);
    create_corridors(d);
    create_stairs(d);
    if (place_pc)
        place_player(d);
    d->generated = 1;
}

void destroy_dungeon(Dungeon *d) {
    if (d->monsters) { free(d->monsters); d->monsters = nullptr; }
    if (d->rooms) { free(d->rooms); d->rooms = nullptr; }
    if (d->up_stairs) { free(d->up_stairs); d->up_stairs = nullptr; }
    if (d->down_stairs) { free(d->down_stairs); d->down_stairs = nullptr; }
    d->num_rooms = 0;
    d->num_up_stairs = 0;
    d->num_down_stairs = 0;
    d->current_room_count = 0;
    d->generated = 0;
}
