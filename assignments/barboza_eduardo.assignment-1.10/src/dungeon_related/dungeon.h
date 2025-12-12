#ifndef DUNGEON_H
#define DUNGEON_H

#include <ncurses.h>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <climits>
#include <vector>
#include <string>
#include "equipment.h"       // For equipment slot definitions
#include "item_instance.h"   // For object instance declarations
#include "../parsing/dice.h" // Ensure the Dice structure is defined

// Constants and macros
#define SAVE_PATH "/.rlg327/dungeon" // our path for saving
#define FILE_MARKER "RLG327-S2025"   // semantic file-type marker
#define VERSION 0                    // file version marker

// Dungeon dimensions and other properties
#define BOARD_WIDTH 80
#define BOARD_HEIGHT 21
#define MIN_ROOMS 6
#define MAX_GEN_ROOMS 10
#define MIN_ROOM_WIDTH 4
#define MIN_ROOM_HEIGHT 3

#define PC_SPEED 10
#define MIN_MONSTERS 6

#define MONSTER_SPEED_MIN 5
#define MONSTER_SPEED_MAX 20

static constexpr float PC_HP_REGEN_RATE = 0.05f;
static constexpr float MONSTER_HP_REGEN_RATE = 0.02f; // HP regen rate per turn
static constexpr float MANA_REGEN_RATE = 0.10f;

// Forward declarations
class Player;
class Monster;

// Cell structure representing a dungeon tile
struct Cell
{
    int type;   // type of cell (e.g., floor, wall, etc.)
    char value; // tile character
    int hardness;
};

enum TerrainType
{
    TERRAIN_NORMAL = 0,
    TERRAIN_LAVA = 1,
    TERRAIN_GRAVITY_WELL = 2,
    TERRAIN_HEAL_MOSS = 3
};

// Stair structure representing a stair tile
struct Stair
{
    int x;
    int y;
    char type; // '<' for up stair, '>' for down stair
};

// Room structure representing a room in the dungeon
struct Room
{
    int x;
    int y;
    int width;
    int height;
};

// Base Character class (common for PC and Monster)
class Character
{
public:
    int x;
    int y;
    int speed;
    bool is_alive;
    char prev_char;

    std::vector<ItemInstance *> inventory; // inventory for picked up items

    int hp;    // current hp
    int maxHp; // for hp regen

    Dice damage; // base damage for the character

    // for spells
    int mana;    // current mana
    int maxMana; // max mana

    int lastHpRegenTime;
    int lastManaRegenTime;

    Character() : x(0),
                  y(0),
                  speed(0),
                  is_alive(true),
                  prev_char(' '),
                  inventory(),
                  hp(0),
                  maxHp(0),
                  damage{0, 0, 0},
                  mana(0),
                  maxMana(0),
                  lastHpRegenTime(0),
                  lastManaRegenTime(0) {}

    virtual ~Character() {}
};

/*
 INLINE HELPER: CALL AT START OF TURN TO UPDATE HP AND MANA.
 We now keep separate timers so that mana regen (which often
 gives at least 1 point per fast turn) doesn’t reset the HP
 accumulator until HP actually goes up.
*/
inline void regenerate(Character *c, int currentTime,
                       float hpRegenRate = PC_HP_REGEN_RATE,
                       float manaRegenRate = MANA_REGEN_RATE)
{
    // --- Hit‐point regeneration ---
    if (c->lastHpRegenTime == 0)
    {
        c->lastHpRegenTime = currentTime;
    }
    else
    {
        int dtHp = currentTime - c->lastHpRegenTime;
        float turns = dtHp / 1000.0f;
        int hpGain = static_cast<int>(turns * hpRegenRate * c->maxHp);
        if (hpGain > 0)
        {
            c->hp = std::min(c->hp + hpGain, c->maxHp);
            // consume the time corresponding to the HP gained
            float consumedTurns = hpGain / (hpRegenRate * c->maxHp);
            int consumedMs = static_cast<int>(consumedTurns * 1000.0f);
            c->lastHpRegenTime += consumedMs;
        }
    }

    // --- Mana regeneration ---
    if (c->lastManaRegenTime == 0)
    {
        c->lastManaRegenTime = currentTime;
    }
    else
    {
        int dtMana = currentTime - c->lastManaRegenTime;
        float turnsM = dtMana / 1000.0f;
        int manaGain = static_cast<int>(turnsM * manaRegenRate * c->maxMana);
        if (manaGain > 0)
        {
            c->mana = std::min(c->mana + manaGain, c->maxMana);
            c->lastManaRegenTime = currentTime;
        }
    }
}

// Player class inheriting from Character
class Player : public Character
{
public:
    char memory[BOARD_HEIGHT][BOARD_WIDTH]; // for fog of war

    ItemInstance *equipment[SLOT_COUNT]; // equipment slots

    Player() : Character()
    {
        for (int y = 0; y < BOARD_HEIGHT; ++y)
        {
            for (int x = 0; x < BOARD_WIDTH; ++x)
            {
                memory[y][x] = ' '; // Initialize memory to empty space
            }
        }

        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            equipment[i] = nullptr; // Initialize equipment slots to nullptr
        }

        maxHp = 100;    // Set max hp for the player
        hp = maxHp;     // Set current hp to max hp
        maxMana = 100;  // Set max mana for the player
        mana = maxMana; // Set current mana to max mana
    }

    ~Player() {} // You might want to free inventory items on pickup if owned elsewhere
};

// Monster class inheriting from Character and adding extra fields
class Monster : public Character
{
public:
    std::string name;        // name of the monster
    std::string description; // description of the monster

    bool unique; // is the monster unique?
    bool boss;
    uint8_t monster_bits;

    char type; // type/symbol of monster
    int color; // color of the monster
    // int speed;                          // speed of the monster
    // Dice damage;                        // base damage for the monster
    // int hp;                             // current hp of the monster
    int rarity;                         // rarity of the monster
    std::vector<std::string> abilities; // abilities of the monster

    // track last seen PC pos.
    int last_seen_pc_x;
    int last_seen_pc_y;

    Monster() : Character(),
                name(""),
                description(""),
                unique(false),
                boss(false),
                monster_bits(0),
                type(' '),
                color(COLOR_WHITE),
                rarity(0),
                last_seen_pc_x(0),
                last_seen_pc_y(0)
    {
    }
    ~Monster() {}
};

// PathNode structure for pathfinding
struct PathNode
{
    int x;
    int y;
    int dist;
};

// Comparison function for path nodes
static inline int pathnode_compare(const void *a, const void *b)
{
    const PathNode *nodeA = reinterpret_cast<const PathNode *>(a);
    const PathNode *nodeB = reinterpret_cast<const PathNode *>(b);
    return nodeA->dist - nodeB->dist;
}

// Event types for scheduling actions
enum ActorType
{
    ACTOR_PLAYER,
    ACTOR_MONSTER
};

// Event structure for movement events
struct Event
{
    int time;
    ActorType type;
    union
    {
        Player *player;
        Monster *monster;
    } actor;
};

// Comparison function for events
static inline int event_compare(const void *a, const void *b)
{
    const Event *eventA = reinterpret_cast<const Event *>(a);
    const Event *eventB = reinterpret_cast<const Event *>(b);
    return eventA->time - eventB->time;
}

// The Dungeon class now has a clear() method that frees its allocated memory.
class Dungeon
{
public:
    Cell dungeon[BOARD_HEIGHT][BOARD_WIDTH]; // dungeon board
    Monster *monsters;                       // dynamically allocated array of monsters
    Room *rooms;                             // dynamically allocated array of rooms
    Stair *up_stairs;                        // dynamically allocated array for upstairs
    Stair *down_stairs;                      // dynamically allocated array for downstairs
    Player player;                           // player instance
    int current_room_count;                  // rooms placed during generation
    int num_rooms;                           // total number of rooms
    int num_up_stairs;
    int num_down_stairs;
    int num_monsters;
    int generated; // flag indicating dungeon is generated
    int level;     // current dungeon level

    std::vector<ItemInstance *> items; // vector of item instances on the floor

    Dungeon() : monsters(nullptr),
                rooms(nullptr),
                up_stairs(nullptr),
                down_stairs(nullptr),
                current_room_count(0),
                num_rooms(0),
                num_up_stairs(0),
                num_down_stairs(0),
                num_monsters(0),
                generated(0),
                level(1)
    {
        for (int y = 0; y < BOARD_HEIGHT; ++y)
            for (int x = 0; x < BOARD_WIDTH; ++x)
            {
                dungeon[y][x].type = 0;
                dungeon[y][x].value = ' ';
                dungeon[y][x].hardness = 0;
            }
    }

    // clear() releases all dynamic memory for the current level.
    void clear()
    {
        if (monsters)
        {
            delete[] monsters;
            monsters = nullptr;
        }
        if (rooms)
        {
            free(rooms);
            rooms = nullptr;
        }
        if (up_stairs)
        {
            free(up_stairs);
            up_stairs = nullptr;
        }
        if (down_stairs)
        {
            free(down_stairs);
            down_stairs = nullptr;
        }
        for (auto it : items)
        {
            delete it;
        }
        items.clear();
        current_room_count = 0;
        num_rooms = 0;
        num_up_stairs = 0;
        num_down_stairs = 0;
        num_monsters = 0;
        generated = 0;
    }

    ~Dungeon()
    {
        clear();
    }
};

// Function declarations
void board_setup(Dungeon *d);
int is_valid_room(Dungeon *d, int x, int y, int w, int h);
void create_rooms(Dungeon *d);
void create_corridors(Dungeon *d);
void create_stairs(Dungeon *d);
void place_player(Dungeon *d);
void print_dungeon(Dungeon *d);
void generate_dungeon(Dungeon *d, bool place_pc);

char *get_save_path();
int save_dungeon(Dungeon *d);
int load_dungeon(Dungeon *d);
void destroy_dungeon(Dungeon *d);

void place_monsters(Dungeon *d, int monster_count);
void random_pc_movement(Dungeon *d);
void move_monster(Dungeon *d, Monster *m);
void check_game_status(Dungeon *d);
int count_alive_monsters(Dungeon *d);
char resolve_terrain(Dungeon *d, int x, int y, char stored);
bool check_and_resolve_collision(Dungeon *d, int x, int y, Monster *exclude);

bool has_line_of_sight(Dungeon *d, int x1, int y1, int x2, int y2);

#endif // DUNGEON_H
