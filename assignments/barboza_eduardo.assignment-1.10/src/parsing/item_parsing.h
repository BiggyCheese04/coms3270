#ifndef ITEM_PARSING_H
#define ITEM_PARSING_H

#include <string>
#include <vector>
#include "dice.h"

// Forward declaration for the object instance class.
class ItemInstance;

class ItemDescription {
public:
  std::string name;
  std::string description;
  std::string type;
  std::string color;
  Dice weight;
  Dice hit;
  Dice damage;    // Damage remains as a Dice
  Dice dodge;
  Dice defense;
  Dice speed;
  Dice attr;
  Dice value;
  bool artifact;
  int rarity;

  /*
  FOR SPELLS
  */
  Dice manaCost;  // Mana cost for spells
  int radius;     // Radius for area of effect spells - 0 if not applicable
  
  // Default constructor
  ItemDescription() : artifact(false), rarity(0),
                      manaCost{0, 0, 0}, radius(0) {}

  // Factory method: Rolls every dice field (except damage) to generate an instance.
  ItemInstance* generateInstance() const;
};

// Function prototypes to parse and print item descriptions.
std::vector<ItemDescription> parse_item_descriptions(const std::string &filepath);
void print_item_descriptions(const std::vector<ItemDescription> &items);

#endif
