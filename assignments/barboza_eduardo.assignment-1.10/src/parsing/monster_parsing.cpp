#include "monster_parsing.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <unordered_set>

using namespace std;

static std::unordered_set<std::string> killedUniqueMonsters;

static bool parse_dice(const std::string &str, Dice &dice)
{
    size_t plusPos = str.find('+');
    size_t dPos = str.find('d');
    if (plusPos == string::npos || dPos == string::npos || dPos < plusPos)
        return false;
    try
    {
        dice.base = stoi(str.substr(0, plusPos));
        dice.dice = stoi(str.substr(plusPos + 1, dPos - plusPos - 1));
        dice.sides = stoi(str.substr(dPos + 1));
    }
    catch (...)
    {
        return false;
    }
    return true;
}

// Utility: Trim whitespace.
static std::string trim(const std::string &s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

/*
PARSE MONSTER DESCRIPTIONS
*/
std::vector<MonsterDescription> parse_monster_descriptions(const std::string &filepath)
{
    std::vector<MonsterDescription> monsters;
    std::ifstream infile(filepath.c_str());
    if (!infile)
    {
        std::cerr << "Error opening monster description file: " << filepath << std::endl;
        return monsters;
    }
    std::string line;
    // Check header line.
    if (!getline(infile, line))
        return monsters;
    if (trim(line) != "RLG327 MONSTER DESCRIPTION 1")
    {
        std::cerr << "Invalid monster description file header" << std::endl;
        exit(1);
    }

    MonsterDescription current;
    bool inMonster = false;
    // Flags for required fields.
    bool gotName = false, gotDesc = false, gotSymb = false, gotColor = false,
         gotSpeed = false, gotDam = false, gotHP = false, gotRrty = false, gotAbil = false;

    while (getline(infile, line))
    {
        line = trim(line);
        if (line.empty())
            continue;
        if (line == "BEGIN MONSTER")
        {
            inMonster = true;
            current = MonsterDescription();
            gotName = gotDesc = gotSymb = gotColor = gotSpeed = gotDam = gotHP = gotRrty = gotAbil = false;
            continue;
        }
        if (line == "END")
        {
            if (gotName && gotDesc && gotSymb && gotColor && gotSpeed &&
                gotDam && gotHP && gotRrty && gotAbil)
            {
                monsters.push_back(current);
            }
            else
            {
                std::cerr << "Warning: Incomplete monster definition, skipping." << std::endl;
            }
            inMonster = false;
            continue;
        }
        if (inMonster)
        {
            std::istringstream iss(line);
            std::string keyword;
            iss >> keyword;
            if (keyword == "NAME")
            {
                if (gotName) continue;
                std::string value;
                getline(iss, value);
                current.name = trim(value);
                gotName = true;
            }
            else if (keyword == "DESC")
            {
                if (gotDesc) continue;
                std::string desc;
                while (getline(infile, line))
                {
                    if (trim(line) == ".")
                        break;
                    desc += line + "\n";
                }
                current.description = desc;
                gotDesc = true;
            }
            else if (keyword == "SYMB")
            {
                if (gotSymb) continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                current.symbol = value.empty() ? ' ' : value[0];
                gotSymb = true;
            }
            else if (keyword == "COLOR")
            {
                if (gotColor) continue;
                std::string value;
                getline(iss, value);
                current.color = trim(value);
                gotColor = true;
            }
            else if (keyword == "SPEED")
            {
                if (gotSpeed) continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.speed))
                    std::cerr << "Error parsing SPEED dice: " << value << std::endl;
                else
                    gotSpeed = true;
            }
            else if (keyword == "DAM")
            {
                if (gotDam) continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.damage))
                    std::cerr << "Error parsing DAM dice: " << value << std::endl;
                else
                    gotDam = true;
            }
            else if (keyword == "HP")
            {
                if (gotHP) continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.hitpoints))
                    std::cerr << "Error parsing HP dice: " << value << std::endl;
                else
                    gotHP = true;
            }
            else if (keyword == "RRTY")
            {
                if (gotRrty) continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                try
                {
                    current.rarity = std::stoi(value);
                    gotRrty = true;
                }
                catch (...)
                {
                    std::cerr << "Error parsing RRTY: " << value << std::endl;
                }
            }
            else if (keyword == "ABIL")
            {
                if (gotAbil) continue;
                std::string abilitiesLine;
                getline(iss, abilitiesLine);
                std::istringstream abilStream(abilitiesLine);
                std::string ability;
                while (abilStream >> ability)
                {
                    current.abilities.push_back(ability);
                }
                gotAbil = true;
            }
        }
    }
    return monsters;
}

// Helper function to roll a Dice.
static int rollDice(const Dice &d) {
    int total = d.base;
    for (int i = 0; i < d.dice; i++) {
        total += (rand() % d.sides) + 1;
    }
    return total;
}

static int parse_monster_color(const std::string &colorStr) {
    std::string firstColor = colorStr;
    // Split on first space
    size_t spacePos = firstColor.find(' ');
    if (spacePos != std::string::npos) {
        firstColor = firstColor.substr(0, spacePos);
    }
    if (firstColor == "BLACK") return 0;
    if (firstColor == "RED") return 1;
    if (firstColor == "GREEN") return 2;
    if (firstColor == "YELLOW") return 3;
    if (firstColor == "BLUE") return 4;
    if (firstColor == "MAGENTA") return 5;
    if (firstColor == "CYAN") return 6;
    if (firstColor == "WHITE") return 7;
    return 0; // Default to BLACK
}

/*
Factory method for MonsterDescription.
Since the Monster class (in dungeon.h) does not have fields for hitpoints or damage,
we will simply roll speed and set the symbol.
You can later extend the Monster class to hold more rolled values.
*/
Monster* MonsterDescription::generateInstance() const {
    Monster* instance = new Monster;

    instance->name = this->name;
    instance->unique = (std::find(abilities.begin(), abilities.end(), "UNIQ") != abilities.end());
    
    //roll speed
    instance->speed = rollDice(this->speed);
    instance->type = this->symbol; // Use the symbol from the description
    instance->color = parse_monster_color(this->color); // Convert string to int
    
    instance->hp = rollDice(this->hitpoints); // Roll hitpoints
    instance->damage = this->damage; // Use the damage from the description
    instance->description = this->description; // Use the description from the file
    instance->is_alive = true; // Set monster as alive
    instance->abilities = this->abilities; // Copy abilities
    instance->boss = (std::find(abilities.begin(),
                                abilities.end(), 
                                "BOSS") != abilities.end());
    instance->rarity = this->rarity; // Set rarity

    //empty inventory until monster picks up items
    
    return instance;
}

/*
PRINT MONSTER DESCRIPTIONS
*/
void print_monster_descriptions(const std::vector<MonsterDescription> &monsters)
{
    for (size_t i = 0; i < monsters.size(); i++)
    {
        const MonsterDescription &m = monsters[i];
        std::cout << m.name << "\n";
        std::cout << m.description;
        std::cout << m.symbol << "\n";
        std::cout << m.color << "\n";
        std::cout << m.speed.base << "+" << m.speed.dice << "d" << m.speed.sides << "\n";
        for (size_t j = 0; j < m.abilities.size(); j++)
        {
            std::cout << m.abilities[j] << (j < m.abilities.size() - 1 ? " " : "");
        }
        std::cout << "\n";
        std::cout << m.hitpoints.base << "+" << m.hitpoints.dice << "d" << m.hitpoints.sides << "\n";
        std::cout << m.damage.base << "+" << m.damage.dice << "d" << m.damage.sides << "\n";
        std::cout << m.rarity << "\n\n";
    }
}
