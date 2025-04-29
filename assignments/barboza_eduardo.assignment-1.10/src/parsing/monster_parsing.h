#ifndef MONSTER_PARSING_H
#define MONSTER_PARSING_H

#include <string>
#include <vector>
#include "dice.h"

// Note: We use the Monster class from dungeon.h as our instance.
#include "../dungeon_related/dungeon.h"

class MonsterDescription {
public:
  std::string name;
  std::string description;
  char symbol;
  std::string color;
  Dice speed;
  Dice damage;      // Damage remains as Dice
  Dice hitpoints;
  int rarity;
  std::vector<std::string> abilities;

  // Default constructor
  MonsterDescription() : symbol(' '), rarity(0) {}

  // Factory method: Generate a Monster instance by rolling dice for all fields except damage.
  // This returns a pointer to a new Monster (defined in dungeon.h).
  Monster* generateInstance() const;
};

std::vector<MonsterDescription> parse_monster_descriptions(const std::string &filepath);
void print_monster_descriptions(const std::vector<MonsterDescription> &monsters);

#endif
