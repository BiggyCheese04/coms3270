#include "item_parsing.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include "../dungeon_related/item_instance.h"

using namespace std;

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

/*
Trims whitespace from the beginning and end of a string.
*/
static std::string trim(const std::string &s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

/*
PARSE ITEM DESCRIPTIONS
*/
std::vector<ItemDescription> parse_item_descriptions(const std::string &filepath)
{
    // list of items
    std::vector<ItemDescription> items;
    std::ifstream infile(filepath.c_str());

    // Check if file opened successfully
    if (!infile)
    {
        std::cerr << "Error opening item description file: " << filepath << std::endl;
        return items;
    }

    std::string line;

    // Check header line.
    if (!getline(infile, line))
        return items;
    if (trim(line) != "RLG327 OBJECT DESCRIPTION 1")
    {
        std::cerr << "Invalid item description file header" << std::endl;
        exit(1);
    }
    ItemDescription current;
    bool inItem = false;
    // Field flags.
    bool gotName = false, gotDesc = false, gotType = false, gotColor = false,
         gotHit = false, gotDam = false, gotDodge = false, gotDef = false,
         gotWeight = false, gotSpeed = false, gotAttr = false, gotVal = false,
         gotArt = false, gotRrty = false;

    while (getline(infile, line))
    {
        line = trim(line);
        if (line.empty())
            continue;
        if (line == "BEGIN OBJECT") // Start a new item
        {
            inItem = true;
            current = ItemDescription();
            // reset all flags
            gotName = gotDesc = gotType = gotColor = gotHit = gotDam = gotDodge = gotDef =
                gotWeight = gotSpeed = gotAttr = gotVal = gotArt = gotRrty = false;
            continue;
        }
        if (line == "END") // End of an item
        {
            if (gotName && gotDesc && gotType && gotColor && gotHit && gotDam &&
                gotDodge && gotDef && gotWeight && gotSpeed && gotAttr && gotVal &&
                gotArt && gotRrty)
            {
                items.push_back(current);
            }
            else
            {
                std::cerr << "Warning: Incomplete item definition, skipping." << std::endl;
            }
            inItem = false;
            continue;
        }
        if (inItem)
        {
            std::istringstream iss(line);
            std::string keyword;
            iss >> keyword;
            if (keyword == "NAME")
            {
                if (gotName)
                    continue;
                std::string value;
                getline(iss, value);
                current.name = trim(value);
                gotName = true;
            }
            else if (keyword == "DESC")
            {
                if (gotDesc)
                    continue;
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
            else if (keyword == "TYPE")
            {
                if (gotType)
                    continue;
                std::string value;
                getline(iss, value);
                current.type = trim(value);
                gotType = true;
            }
            else if (keyword == "COLOR")
            {
                if (gotColor)
                    continue;
                std::string value;
                getline(iss, value);
                current.color = trim(value);
                gotColor = true;
            }
            else if (keyword == "HIT")
            {
                if (gotHit)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.hit))
                    std::cerr << "Error parsing HIT dice: " << value << std::endl;
                else
                    gotHit = true;
            }
            else if (keyword == "DAM")
            {
                if (gotDam)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.damage))
                    std::cerr << "Error parsing DAM dice: " << value << std::endl;
                else
                    gotDam = true;
            }
            else if (keyword == "DODGE")
            {
                if (gotDodge)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                Dice d;
                if (!parse_dice(value, d))
                    std::cerr << "Error parsing DODGE dice: " << value << std::endl;
                else
                {
                    current.dodge = d;
                    gotDodge = true;
                }
            }
            else if (keyword == "DEF")
            {
                if (gotDef)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                Dice d;
                if (!parse_dice(value, d))
                    std::cerr << "Error parsing DEF dice: " << value << std::endl;
                else
                {
                    current.defense = d;
                    gotDef = true;
                }
            }
            else if (keyword == "WEIGHT")
            {
                if (gotWeight)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.weight))
                    std::cerr << "Error parsing WEIGHT dice: " << value << std::endl;
                else
                    gotWeight = true;
            }
            else if (keyword == "SPEED")
            {
                if (gotSpeed)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.speed))
                    std::cerr << "Error parsing SPEED dice: " << value << std::endl;
                else
                    gotSpeed = true;
            }
            else if (keyword == "ATTR")
            {
                if (gotAttr)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.attr))
                    std::cerr << "Error parsing ATTR dice: " << value << std::endl;
                else
                    gotAttr = true;
            }
            else if (keyword == "VAL")
            {
                if (gotVal)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                if (!parse_dice(value, current.value))
                    std::cerr << "Error parsing VAL dice: " << value << std::endl;
                else
                    gotVal = true;
            }
            else if (keyword == "ART")
            {
                if (gotArt)
                    continue;
                std::string value;
                getline(iss, value);
                value = trim(value);
                current.artifact = (value == "TRUE");
                gotArt = true;
            }
            else if (keyword == "RRTY")
            {
                if (gotRrty)
                    continue;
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
            else if (keyword == "MANA") //PARSE MANA - OPTIONAL FIELD
            {
                std::string v;
                getline(iss, v);
                if (!parse_dice(trim(v), current.manaCost))
                    std::cerr << "Error parsing MANA: " << v << "\n";
            }
            else if (keyword == "RADIUS")   //PARSE RADIUS - OPTIONAL FIELD
            {
                std::string v;
                getline(iss, v);
                current.radius = std::stoi(trim(v));
            }
        }
    }
    return items;
}

// Helper function to "roll" a Dice.
static int rollDice(const Dice &d)
{
    int total = d.base;
    for (int i = 0; i < d.dice; i++)
    {
        total += (rand() % d.sides) + 1;
    }
    return total;
}

/*
Factory method implementation: Roll every dice field (except damage) and
populate a new ItemInstance.
*/
ItemInstance *ItemDescription::generateInstance() const
{

    ItemInstance *instance = new ItemInstance;
    instance->name = name;
    instance->type = itemTypeStrToChar(type); // convert string to char

    // Parse color - split on first space
    std::string colorStr = color;
    size_t spacePos = colorStr.find(' ');
    if (spacePos != std::string::npos)
    {
        colorStr = colorStr.substr(0, spacePos);
    }
    instance->color = parse_color_string_to_int(colorStr);

    // instance->color = parse_color_string_to_int(color); //convert string to int
    instance->weight = rollDice(weight);
    instance->hit = rollDice(hit);
    instance->damage = damage; // keep damage as Dice
    instance->dodge = rollDice(dodge);
    instance->defense = rollDice(defense);
    instance->speed = rollDice(speed);
    instance->attr = rollDice(attr);
    instance->value = rollDice(value);
    instance->artifact = artifact;
    instance->description = description;
    instance->rarity = rarity;

    //for spells
    instance->manaCost = rollDice(manaCost);
    instance->radius = radius; // 0 if not applicable


    return instance;
}

/*
PRINT ITEM DESCRIPTIONS
*/
void print_item_descriptions(const std::vector<ItemDescription> &items)
{
    for (size_t i = 0; i < items.size(); i++)
    {
        const ItemDescription &it = items[i];
        std::cout << it.name << "\n";
        std::cout << it.type << "\n";
        std::cout << it.color << "\n";
        std::cout << it.weight.base << "+" << it.weight.dice << "d" << it.weight.sides << "\n";
        std::cout << it.hit.base << "+" << it.hit.dice << "d" << it.hit.sides << "\n";
        std::cout << it.damage.base << "+" << it.damage.dice << "d" << it.damage.sides << "\n";
        std::cout << it.attr.base << "+" << it.attr.dice << "d" << it.attr.sides << "\n";
        std::cout << it.value.base << "+" << it.value.dice << "d" << it.value.sides << "\n";
        std::cout << it.dodge.base << "+" << it.dodge.dice << "d" << it.dodge.sides << "\n";
        std::cout << it.defense.base << "+" << it.defense.dice << "d" << it.defense.sides << "\n";
        std::cout << it.speed.base << "+" << it.speed.dice << "d" << it.speed.sides << "\n";
        std::cout << (it.artifact ? "TRUE" : "FALSE") << "\n";
        std::cout << it.rarity << "\n";
        std::cout << it.description << "\n\n";
    }
}
