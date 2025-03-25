#ifndef DUNGEON_H
#define DUNGEON_H

#include <ncurses.h> //for ncurses functions
#include <stdbool.h> //for bool type to simplify stuff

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

#define PC_SPEED 10
#define MIN_MONSTERS 6

#define MONSTER_SPEED_MIN 5
#define MONSTER_SPEED_MAX 20

//cell struct representing a tile/cell in our dungeon
typedef struct {
    int type;
    char value;
    int hardness;
} Cell;

//stair struct representing a stair tile in our dungeon
typedef struct {
    int x;
    int y;
    char type; // '<' for up stair, '>' for down stair
} Stair;

//Room structure;
//x and y correspond to top left coords of a room
//also stores width and height of room
typedef struct {
    int x; 
    int y;
    int width;
    int height;
} Room;

//Player structure
typedef struct {
    int x;
    int y;
    int speed;
    bool is_alive;
    char prev_char;
} Player;

//Monster structure
typedef struct {
    int x;
    int y; 
    int speed;
    bool is_alive;
    uint8_t monster_bits;
    char type;
    char prev_char;
    int last_seen_pc_x;
    int last_seen_pc_y;
} Monster;

/* PATHFINDING STRUCT AND COMPARISON*/
typedef struct {
    int x;
    int y;
    int dist;
} PathNode;

// Comparison function for pathfinding (declare as static inline)
static inline int pathnode_compare(const void *a, const void *b) {
    const PathNode *nodeA = (const PathNode*)a;
    const PathNode *nodeB = (const PathNode*)b;
    return nodeA->dist - nodeB->dist;
}

/* STRUCT REPRESENTATION OF AN EVENT - A PLAYER OR MONSTER MOVEMENT*/
typedef struct {
    int time;
    enum { ACTOR_PLAYER, ACTOR_MONSTER } type;
    union {
        Player *player;
        Monster *monster;
    } actor;
} Event;

// Comparison function for events (declare as static inline)
static inline int event_compare(const void *a, const void *b) {
    const Event *eventA = (const Event*)a;
    const Event *eventB = (const Event*)b;
    return eventA->time - eventB->time;
}

/* BIG SILLY DUNGEON STRUCT*/
//contains all the information we need to generate and save/load a dungeon
typedef struct {
    Cell dungeon[BOARD_HEIGHT][BOARD_WIDTH]; //our dungeon board
    Monster *monsters;    // dynamically allocated array of monsters
    Room *rooms;         // dynamically allocated array of rooms
    Stair *up_stairs;    // dynamically allocated array for upstairs
    Stair *down_stairs;  // dynamically allocated array for downstairs
    Player player;      // player position
    int current_room_count; // rooms placed during generation
    int num_rooms;          // total number of rooms (loaded or generated)
    int num_up_stairs;
    int num_down_stairs;
    int num_monsters;
    int generated;          // flag indicating dungeon is generated
    int level;              // current dungeon level
} Dungeon;

/* DUNGEON GENERATOR METHODS */
void board_setup(Dungeon *d);
int is_valid_room(Dungeon *d, int x, int y, int w, int h);
void create_rooms(Dungeon *d);
void create_corridors(Dungeon *d);
void create_stairs(Dungeon *d);
void place_player(Dungeon *d);
void print_dungeon(Dungeon *d);
void generate_dungeon(Dungeon *d, bool place_pc);

/* SAVE AND LOAD METHODS */
char* get_save_path();
int save_dungeon(Dungeon *d);
int load_dungeon(Dungeon *d);

/* DESTROY DUNGEON (free dynamically allocated memory) */
void destroy_dungeon(Dungeon *d);

/* CHARACTER MOVEMENT AND EVENT QUEUE MANAGEMENT */
void place_monsters(Dungeon *d, int monster_count);
void random_pc_movement(Dungeon *d);
void move_monster(Dungeon *d, Monster *m);
void check_game_status(Dungeon *d);
int count_alive_monsters(Dungeon *d);
char resolve_terrain(Dungeon *d, int x, int y, char stored);
bool check_and_resolve_collision(Dungeon *d, int x, int y, Monster *exclude);

/* EVENT QUEUE HELPER */
//void schedule_next_event(MinHeap *event_queue, void *actor, int current_time, int is_player);

/* LINE-OF-SIGHT CHECK */
bool has_line_of_sight(Dungeon *d, int x1, int y1, int x2, int y2);

/* EXTERNAL DISTANCE MAPS (populated by run_pathfinding_methods) */
// extern int non_tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];
// extern int tunnel_map[BOARD_HEIGHT][BOARD_WIDTH];

#endif
