#ifndef ITEM_INSTANCE_H
#define ITEM_INSTANCE_H

#include <string>
#include <vector>
#include <ncurses.h>
#include "../parsing/dice.h"  // Adjust relative path if needed

// Forward declaration of Dungeon and ItemDescription to break circular dependencies.
class Dungeon;
class ItemDescription;

// Class for dynamic object (item) instances in the dungeon.
// According to the assignment spec, all dice fields (except damage) are rolled into integers.
class ItemInstance {
public:
    std::string name;
    char type;        // Will be set according to mapping (e.g., WEAPON -> '|')
    int color;
    int weight;
    int hit;  //
    Dice damage;      // Damage remains as a Dice (roll later at inventory time, if desired)
    int attr; // Attribute bonus (e.g., STR, DEX, etc.)
    int value;  // Value of the item (gold value, etc.)
    int dodge;
    int defense;
    int speed;
    int rarity;
    bool artifact;
    std::string description;

    // For spells
    int manaCost;
    int radius; // Radius for area of effect spells - 0 if not applicable

    bool isLight;

    // Position of the item on the dungeon floor.
    int x;
    int y;

    ItemInstance()
      : name(""), type('*'), color(0), weight(0), hit(0), attr(0),
        value(0), dodge(0), defense(0), speed(0), rarity(0), artifact(false),
        description(""), manaCost(0), radius(0), x(0), y(0) {}

    // Destructor to clean up dynamically allocated memory, if any.
    ~ItemInstance() {}
};

// Converts an item type string to its display character based on the assignment mapping.
char itemTypeStrToChar(const std::string &type);

int parse_color_string_to_int(const std::string &color);

// Factory function to create an item instance from an item description.
// The generateInstance() method in ItemDescription (from your item_parsing module)
// should perform the dice rolls for every field except damage.
ItemInstance* createItemInstance(const ItemDescription &desc);

// Places a specified number of item instances on the dungeon floor.
// Items will be stored in the Dungeon's items vector.
void place_items(Dungeon *d, int num_items = 10);

// Checks and enforces artifact uniqueness (so that only one instance of an artifact exists).
//void check_for_artifacts(Dungeon *d);


// Returns a vector of parsed item descriptions.
std::vector<ItemDescription> parse_items();

#endif
