#ifndef DUNGEON_H
#define DUNGEON_H

#define SAVE_PATH "/.rlg327/dungeon" //our path for saving
#define FILE_MARKER "RLG327-S2025" //(12 BYTE) semantic file-type maerker
#define VERSION 0 //(4 BYTE) unsigned 32-bit int file version maerker with value 0

//constants for dungeon dimensions and other properties
#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6
#define MAX_ROOMS 10
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3


// Struct Definitions
typedef struct {
    int type;
    char value;
    int hardness;
} Cell;

typedef struct {
    int x, y;
    char type; // '<' for up stair, '>' for down stair
} Stair;

typedef struct {
    int x, y, width, height;
} Room;

typedef struct {
    int x, y;
} Player;

typedef struct {
    Cell dungeon[BOARD_HEIGHT][BOARD_WIDTH];
    Room rooms[MAX_ROOMS];
    Stair up_stairs[MAX_ROOMS];
    Stair down_stairs[MAX_ROOMS];
    Player player;
    int current_room_count;
    int num_rooms;
    int num_up_stairs;
    int num_down_stairs;
    int generated; //flag if dungeon is generated
} Dungeon;

/*DUNGEON GENERATOR METHODS*/
void board_setup(Dungeon *d);
int is_valid_room(Dungeon *d,int x, int y, int w, int h);
void create_rooms(Dungeon *d);
void create_corridors(Dungeon *d);
void create_stairs(Dungeon *d);
void place_player(Dungeon *d);
void print_dungeon(Dungeon *d);
void generate_dungeon(Dungeon *d);

/*SAVE AND LOAD METHODS*/
char* get_save_path();
int save_dungeon(Dungeon *d);
int load_dungeon(Dungeon *d);

#endif