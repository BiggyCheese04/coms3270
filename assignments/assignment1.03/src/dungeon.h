#ifndef DUNGEON_H
#define DUNGEON_H

#define SAVE_PATH "/.rlg327/dungeon"    // our path for saving
#define FILE_MARKER "RLG327-S2025"      // (12 BYTE) semantic file-type marker
#define VERSION 0                     // (4 BYTE) unsigned 32-bit int file version marker

//constants for dungeon dimensions and other properties
#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6
#define MAX_GEN_ROOMS 10  //(we're generating between 6 and 10 rooms for aesthetics)
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

//cell struct representing a tile/cell in our dungeon
typedef struct {
    int type;
    char value;
    int hardness;
} Cell;

//stair struct representing a stair tile in our dungeon
typedef struct {
    int x, y;
    char type; // '<' for up stair, '>' for down stair
} Stair;

//Room structure;
//x and y correspond to top left coords of a room
//also stores width and height of room
typedef struct {
    int x, y, width, height;
} Room;

//Player structure
typedef struct {
    int x, y;
} Player;

//our silly dungeon struct
//contains all the information we need to generate and save/load a dungeon
typedef struct {
    Cell dungeon[BOARD_HEIGHT][BOARD_WIDTH]; //our dungeon board
    Room *rooms;         // dynamically allocated array of rooms
    Stair *up_stairs;    // dynamically allocated array for upstairs
    Stair *down_stairs;  // dynamically allocated array for downstairs
    Player player;      // player position
    int current_room_count; // rooms placed during generation
    int num_rooms;          // total number of rooms (loaded or generated)
    int num_up_stairs;
    int num_down_stairs;
    int generated;          // flag indicating dungeon is generated
} Dungeon;

/* DUNGEON GENERATOR METHODS */
void board_setup(Dungeon *d);
int is_valid_room(Dungeon *d, int x, int y, int w, int h);
void create_rooms(Dungeon *d);
void create_corridors(Dungeon *d);
void create_stairs(Dungeon *d);
void place_player(Dungeon *d);
void print_dungeon(Dungeon *d);
void generate_dungeon(Dungeon *d);

/* SAVE AND LOAD METHODS */
char* get_save_path();
int save_dungeon(Dungeon *d);
int load_dungeon(Dungeon *d);

/* DESTROY DUNGEON (free dynamically allocated memory) */
void destroy_dungeon(Dungeon *d);

#endif
