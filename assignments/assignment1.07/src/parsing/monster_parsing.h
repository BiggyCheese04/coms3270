#ifndef MONSTER_PARSING_H
#define MONSTER_PARSING_H

#include <string>
#include <vector>
#include "dice.h"

/// Monster description structure.
struct MonsterDescription {
  std::string name;
  std::string description;
  char symbol;
  std::string color;
  Dice speed;
  Dice damage;
  Dice hitpoints;
  int rarity;
  std::vector<std::string> abilities;
};

// Parses the monster description file at the given filepath.
std::vector<MonsterDescription> parse_monster_descriptions(const std::string &filepath);

// Prints each monster’s fields (one per line, with a blank line between monsters) in the order:
// NAME, DESC, SYMB, COLOR, SPEED, DAM, HP, RRTY, ABIL.
void print_monster_descriptions(const std::vector<MonsterDescription> &monsters);

#endif
