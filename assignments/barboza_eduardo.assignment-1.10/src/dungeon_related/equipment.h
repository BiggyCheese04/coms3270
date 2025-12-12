#ifndef EQUIPMENT_H
#define EQUIPMENT_H

// One slot each: Weapon, Offhand, Ranged, Armor, Helmet, Cloak, Gloves,
// Boots, Amulet, Light; two for Rings (Ring1 & Ring2).
enum EquipmentSlot {
    SLOT_WEAPON,
    SLOT_OFFHAND,
    SLOT_RANGED,
    SLOT_ARMOR,
    SLOT_HELMET,
    SLOT_CLOAK,
    SLOT_GLOVES,
    SLOT_BOOTS,
    SLOT_AMULET,
    SLOT_LIGHT,
    SLOT_RING1,
    SLOT_RING2,
    SLOT_BOOK1,
    SLOT_BOOK2,
    SLOT_COUNT
};

// Human-readable names for prompts/listings.
extern const char* equipmentSlotNames[SLOT_COUNT];

#endif
