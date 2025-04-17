#include "item_instance.h"
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>
#include <unordered_set>
#include "../dungeon_related/dungeon.h"
#include "../parsing/item_parsing.h" // For parse_item_descriptions and ItemDescription
#include <ncurses.h>

static std::unordered_set<std::string> artifactsPlaced;

char itemTypeStrToChar(const std::string &type) {
    if (type == "WEAPON") return '|';
    else if (type == "OFFHAND") return ')';
    else if (type == "RANGED") return '}';
    else if (type == "ARMOR") return '[';
    else if (type == "HELMET") return ']';
    else if (type == "CLOAK") return '(';
    else if (type == "GLOVES") return '{';
    else if (type == "BOOTS") return '\\';
    else if (type == "RING") return '=';
    else if (type == "AMULET") return '"';
    else if (type == "LIGHT") return '_';
    else if (type == "SCROLL") return '~';
    else if (type == "BOOK") return '?';
    else if (type == "FLASK") return '!';
    else if (type == "GOLD") return '$';
    else if (type == "AMMUNITION") return '/';
    else if (type == "FOOD") return ',';
    else if (type == "WAND") return '-';
    else if (type == "CONTAINER") return '%';
    else if (type == "STACK") return '&';
    else return '*';
}

int parse_color_string_to_int(const std::string &color) {
    if (color == "BLACK") return 0;
    if (color == "RED") return 1;
    if (color == "GREEN") return 2;
    if (color == "YELLOW") return 3;
    if (color == "BLUE") return 4;
    if (color == "MAGENTA") return 5;
    if (color == "CYAN") return 6;
    if (color == "WHITE") return 7;
    return 0; // default to black
}

ItemInstance* createItemInstance(const ItemDescription &desc) {
    // Use the factory method from ItemDescription which rolls dice for every field except damage.
    return desc.generateInstance();
}

void place_items(Dungeon *d, int num_items) {
    const char *home = getenv("HOME");
    if (!home) {
        fprintf(stderr, "HOME environment variable not set.\n");
        return;
    }
    std::string itemPath = std::string(home) + "/.rlg327/object_desc.txt";
    std::vector<ItemDescription> itemsDesc = parse_item_descriptions(itemPath);
    if (itemsDesc.empty()) {
        fprintf(stderr, "No item descriptions found.\n");
        return;
    }
    
    for (int i = 0; i < num_items; i++) {
        bool placed = false;
        int attempts = 0;
        while (!placed && attempts < 1000) {
            attempts++;
            int idx = rand() % itemsDesc.size();
            ItemDescription candidate = itemsDesc[idx];

            if (candidate.artifact && artifactsPlaced.count(candidate.name)) {
                continue; // Skip if the artifact is already placed.
            }

            int roll = rand() % 100;
            if (roll >= candidate.rarity)
                continue;

            // Create a new item instance using the factory method.
            ItemInstance *instance = createItemInstance(candidate);

            // Mark the artifact as placed.
            if (instance->artifact) {
                artifactsPlaced.insert(candidate.name); // Mark the artifact as placed.
            }

            // Check artifact uniqueness.
            if (candidate.artifact) {
                bool exists = false;
                for (auto item : d->items) {
                    if (item->name == candidate.name) {
                        exists = true;
                        break;
                    }
                }
                if (exists)
                    continue;
            }

            instance->type = itemTypeStrToChar(candidate.type);
            
            // Choose a random floor cell (with hardness 0).
            int pos_attempts = 0;
            int randX, randY;
            while (pos_attempts < 1000) {
                pos_attempts++;
                randX = rand() % BOARD_WIDTH;
                randY = rand() % BOARD_HEIGHT;
                if (d->dungeon[randY][randX].hardness == 0)
                    break;
            }
            if (pos_attempts >= 1000) {
                delete instance;
                continue;
            }
            instance->x = randX;
            instance->y = randY;
            d->items.push_back(instance);
            
            // Update the dungeon cell to show the item's symbol if it is a floor.
            if (d->dungeon[randY][randX].value == '.' || d->dungeon[randY][randX].value == '#') {
                d->dungeon[randY][randX].value = instance->type;
            }
            placed = true;
        }
        if (!placed) {
            fprintf(stderr, "Warning: Could only place %d items.\n", i);
            break;
        }
    }
}

void check_for_artifacts(Dungeon *d) {
    // (Optional) Enforce that only one instance of each artifact exists.
    // Implementation may vary.
}

void display_inventory(Dungeon *d) {
    clear();
    mvprintw(0, 0, "Inventory:");
    int line = 1;
    for (auto item : d->player.inventory) {
        mvprintw(line++, 0, "%s (%c)", item->name.c_str(), item->type);
    }
    mvprintw(line + 1, 0, "Press any key to continue...");
    refresh();
    getch();
}

std::vector<ItemDescription> parse_items() {
    const char *home = getenv("HOME");
    if (!home) return std::vector<ItemDescription>();
    std::string itemPath = std::string(home) + "/.rlg327/object_desc.txt";
    return parse_item_descriptions(itemPath);
}
