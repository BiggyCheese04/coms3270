#ifndef ITEM_PARSING_H
#define ITEM_PARSING_H

#include <string>
#include <vector>
#include "dice.h"

/// Item description structure.
struct ItemDescription {
  std::string name;
  std::string description;
  std::string type;
  std::string color;
  Dice weight;
  Dice hit;
  Dice damage;
  Dice dodge;
  Dice defense;
  Dice speed;
  Dice attr;
  Dice value;
  bool artifact;
  int rarity;
};

// Parses the item description file at the given filepath.
std::vector<ItemDescription> parse_item_descriptions(const std::string &filepath);

// Prints each item’s fields (one per line, with a blank line between items) in the order:
// NAME, DESC, TYPE, COLOR, HIT, DAM, DODGE, DEF, WEIGHT, SPEED, ATTR, VAL, ART, RRTY.
void print_item_descriptions(const std::vector<ItemDescription> &items);

#endif
