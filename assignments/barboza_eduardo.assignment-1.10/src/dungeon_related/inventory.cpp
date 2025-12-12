// File: src/utils_and_features/inventory.cpp
#include "inventory.h"
#include <ncurses.h>
#include <algorithm>
#include <sstream>

// Helper: map item char to EquipmentSlot.
static int get_slot_for_item(Dungeon *d, ItemInstance *item)
{
    switch (item->type)
    {
    case '|':
        return SLOT_WEAPON;
    case ')':
        return SLOT_OFFHAND;
    case '}':
        return SLOT_RANGED;
    case '[':
        return SLOT_ARMOR;
    case ']':
        return SLOT_HELMET;
    case '(':
        return SLOT_CLOAK;
    case '{':
        return SLOT_GLOVES;
    case '\\':
        return SLOT_BOOTS;
    case '"':
        return SLOT_AMULET;
    case '_':
        return SLOT_LIGHT;
    case '=': // ring: pick first free
        if (!d->player.equipment[SLOT_RING1])
            return SLOT_RING1;
        if (!d->player.equipment[SLOT_RING2])
            return SLOT_RING2;
        return SLOT_RING1;
    case '?':   //spellbook: pick first free
        if (!d->player.equipment[SLOT_BOOK1])
            return SLOT_BOOK1;
        if (!d->player.equipment[SLOT_BOOK2])
            return SLOT_BOOK2;
    default:
        return -1;
    }
}

// —— Pickup ——
// Pick up ALL floor items at PC’s cell, up to 10 carry slots.
void pickup_items(Dungeon *d)
{
    std::vector<std::pair<int, ItemInstance *>> picked;
    auto &floor = d->items;
    for (auto it = floor.begin(); it != floor.end();)
    {
        if ((*it)->x == d->player.x && (*it)->y == d->player.y &&
            d->player.inventory.size() < 10)
        {
            int slot = d->player.inventory.size();
            d->player.inventory.push_back(*it);
            picked.emplace_back(slot, *it);
            it = floor.erase(it);
        }
        else
        {
            ++it;
        }
    }

    clear();
    int line = 0;
    if (picked.empty())
    {
        mvprintw(line++, 0, "No item here or inventory full.");
    }
    else
    {
        for (auto &p : picked)
        {
            char label = '0' + p.first;
            mvprintw(line++, 0, "Picked up [%c] %s", label, p.second->name.c_str());
        }
    }
    mvprintw(line + 1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— Wear ——
// Prompt for carry slot (0–9), then equip into correct slot (swap if needed).
void wear_item(Dungeon *d)
{
    if (d->player.inventory.empty())
    {
        clear();
        mvprintw(0, 0, "Nothing to wear.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }
    clear();
    mvprintw(0, 0, "Wear which item? (0-9, ESC to cancel)");
    int line = 1;
    for (int i = 0; i < (int)d->player.inventory.size(); ++i)
    {
        mvprintw(line++, 0, "[%c] %s", '0' + i, d->player.inventory[i]->name.c_str());
    }
    refresh();
    int ch = getch();
    if (ch < '0' || ch > '9')
        return;
    int idx = ch - '0';
    if (idx >= (int)d->player.inventory.size())
        return;

    ItemInstance *item = d->player.inventory[idx];
    int slot = get_slot_for_item(d, item);
    if (slot < 0)
    {
        clear();
        mvprintw(0, 0, "Cannot wear that item.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }

    // Swap if slot occupied
    ItemInstance *old = d->player.equipment[slot];
    d->player.equipment[slot] = item;
    d->player.inventory.erase(d->player.inventory.begin() + idx);
    if (old)
    {
        d->player.inventory.push_back(old);
    }

    clear();
    mvprintw(0, 0, "Wore %s into %s slot", item->name.c_str(), equipmentSlotNames[slot]);
    mvprintw(1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— Take Off ——
// Prompt for equipment slot (a–l), then move to carry if space.
void take_off_item(Dungeon *d)
{
    clear();
    mvprintw(0, 0, "Take off which slot? (a-l, ESC to cancel)");
    int line = 1;
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        ItemInstance *it = d->player.equipment[i];
        mvprintw(line++, 0, "[%c] %s: %s",
                 'a' + i,
                 equipmentSlotNames[i],
                 it ? it->name.c_str() : "(empty)");
    }
    refresh();
    int ch = getch();
    if (ch < 'a' || ch > 'a' + SLOT_COUNT - 1)
        return;
    int slot = ch - 'a';
    ItemInstance *item = d->player.equipment[slot];
    if (!item)
    {
        clear();
        mvprintw(0, 0, "Slot empty.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }
    if (d->player.inventory.size() >= 10)
    {
        clear();
        mvprintw(0, 0, "Carry full.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }
    d->player.equipment[slot] = nullptr;
    d->player.inventory.push_back(item);
    clear();
    mvprintw(0, 0, "Took off %s from %s slot", item->name.c_str(), equipmentSlotNames[slot]);
    mvprintw(1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— Drop ——
// Prompt for carry slot, then place on floor at PC.
void drop_item(Dungeon *d)
{
    if (d->player.inventory.empty())
    {
        clear();
        mvprintw(0, 0, "Nothing to drop.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }
    clear();
    mvprintw(0, 0, "Drop which item? (0-9, ESC to cancel)");
    int line = 1;
    for (int i = 0; i < (int)d->player.inventory.size(); ++i)
    {
        mvprintw(line++, 0, "[%c] %s", '0' + i, d->player.inventory[i]->name.c_str());
    }
    refresh();
    int ch = getch();
    if (ch < '0' || ch > '9')
        return;
    int idx = ch - '0';
    if (idx >= (int)d->player.inventory.size())
        return;

    ItemInstance *item = d->player.inventory[idx];
    item->x = d->player.x;
    item->y = d->player.y;
    d->items.push_back(item);
    d->player.inventory.erase(d->player.inventory.begin() + idx);

    clear();
    mvprintw(0, 0, "Dropped %s", item->name.c_str());
    mvprintw(1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— Expunge ——
// Prompt for carry slot, then delete permanently.
void expunge_item(Dungeon *d)
{
    if (d->player.inventory.empty())
    {
        clear();
        mvprintw(0, 0, "Nothing to expunge.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }
    clear();
    mvprintw(0, 0, "Expunge which item? (0-9, ESC to cancel)");
    int line = 1;
    for (int i = 0; i < (int)d->player.inventory.size(); ++i)
    {
        mvprintw(line++, 0, "[%c] %s", '0' + i, d->player.inventory[i]->name.c_str());
    }
    refresh();
    int ch = getch();
    if (ch < '0' || ch > '9')
        return;
    int idx = ch - '0';
    if (idx >= (int)d->player.inventory.size())
        return;

    ItemInstance *item = d->player.inventory[idx];

    std::string name = item->name;
    delete item;
    d->player.inventory.erase(d->player.inventory.begin() + idx);

    clear();
    mvprintw(0, 0, "Expunged %s", name.c_str());
    mvprintw(1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— Inspect ——
// Prompt for carry slot, then show detailed description.
void inspect_item(Dungeon *d)
{
    if (d->player.inventory.empty())
    {
        clear();
        mvprintw(0, 0, "Nothing to inspect.");
        mvprintw(1, 0, "Press any key...");
        refresh();
        getch();
        return;
    }

    // Prompt for carry slot (0–9).
    clear();
    mvprintw(0, 0, "Inspect which item? (0-9, ESC to cancel)");
    int line = 1;
    for (int i = 0; i < (int)d->player.inventory.size(); ++i)
    {
        mvprintw(line++, 0, "[%c] %s", '0' + i, d->player.inventory[i]->name.c_str());
    }
    refresh();
    int ch = getch();
    if (ch < '0' || ch > '9')
        return;
    int idx = ch - '0';
    if (idx >= (int)d->player.inventory.size())
        return;

    ItemInstance *item = d->player.inventory[idx];
    clear();
    int l = 0;

    // Print item details.
    mvprintw(l++, 0, "Name: %s", item->name.c_str());
    mvprintw(l++, 0, "Type: %s", equipmentSlotNames[get_slot_for_item(d, item)]);
    mvprintw(l++, 0, "Artifact: %s", item->artifact ? "YES" : "NO");
    mvprintw(l++, 0, "Rarity: %d", item->rarity);
    mvprintw(l++, 0, "Weight: %d", item->weight);
    mvprintw(l++, 0, "Hit: %d", item->hit);
    mvprintw(l++, 0, "Damage: %d+%dd%d",
             item->damage.base, item->damage.dice, item->damage.sides);
    mvprintw(l++, 0, "Dodge: %d", item->dodge);
    mvprintw(l++, 0, "Defense: %d", item->defense);
    mvprintw(l++, 0, "Speed: %d", item->speed);
    if (item->manaCost > 0)
    {
        mvprintw(l++, 0, "Mana Cost: %d", item->manaCost);
        mvprintw(l++, 0, "Radius: %d", item->radius);
    }
    else
    {
        mvprintw(l++, 0, "Mana Cost: N/A");
        mvprintw(l++, 0, "Radius: N/A");
    }
    mvprintw(l++, 0, "Attr: %d", item->attr);
    mvprintw(l++, 0, "Color: %d", item->color);
    mvprintw(l++, 0, "Value: %d", item->value);
    mvprintw(l++, 0, "Type: %c", item->type);

    mvprintw(l++, 0, "Desc:");
    {
        std::istringstream descs(item->description);
        std::string dl;
        while (std::getline(descs, dl) && l < LINES - 2)
        {
            mvprintw(l++, 2, "%s", dl.c_str());
        }
    }
    
    mvprintw(LINES - 1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— List Inventory ——
// Prefix each entry with its carry-slot label 0–9.
void display_inventory(Dungeon *d)
{
    clear();
    mvprintw(0, 0, "Inventory:");
    int line = 1;
    for (int i = 0; i < (int)d->player.inventory.size() && line < LINES - 1; ++i)
    {
        auto *it = d->player.inventory[i];
        mvprintw(line++, 0, "[%c] %s : %c",
                 '0' + i, it->name.c_str(), it->type);
    }
    mvprintw(LINES - 1, 0, "Press any key to continue...");
    refresh();
    getch();
}

// —— List Equipment ——
// Prefix each entry with its slot letter a–l.
void display_equipment(Dungeon *d)
{
    clear();
    mvprintw(0, 0, "Equipment:");
    int line = 1;
    for (int i = 0; i < SLOT_COUNT && line < LINES - 1; ++i)
    {
        auto *it = d->player.equipment[i];
        if (it)
        {
            mvprintw(line++, 0, "[%c] %-7s: %s (%c)",
                     'a' + i,
                     equipmentSlotNames[i],
                     it->name.c_str(),
                     it->type);
        }
        else
        {
            mvprintw(line++, 0, "[%c] %-7s: (empty)",
                     'a' + i,
                     equipmentSlotNames[i]);
        }
    }
    mvprintw(LINES - 1, 0, "Press any key to continue...");
    refresh();
    getch();
}
