#include <cstdlib>

#include "movement.h"
#include "../dungeon_related/dungeon.h"
#include "../utils_and_features/pathfinding.h"
#include "../dungeon_related/combat.h"

/*
PC MOVEMENT
- CURRENT VERSION USES ROUND BASED COMBAT
*/
void move_pc(Dungeon *d, int dx, int dy) {
    int new_x = d->player.x + dx;
    int new_y = d->player.y + dy;
    
    if (new_x < 0 || new_x >= BOARD_WIDTH ||
        new_y < 0 || new_y >= BOARD_HEIGHT)
        return;
    
    Cell *target = &d->dungeon[new_y][new_x];

    if (target->hardness != 0) return; // Can't move through walls!

    //check if monster here; attack if so
    for (int i = 0; i < d->num_monsters; ++i) {

        Monster &m = d->monsters[i];

        if (m.is_alive && m.x == new_x && m.y == new_y) {
            pc_attack(d, new_x, new_y);
            return; // one attack per turn
        }
    }

    //fall through; normal movement
    d->dungeon[d->player.y][d->player.x].value = 
        resolve_terrain(d, d->player.x, d->player.y, d->player.prev_char);
    d->player.x = new_x;
    d->player.y = new_y;
    d->player.prev_char = target->value;
    d->dungeon[d->player.y][d->player.x].value = '@'; // Set player position
}

/*
HANDLE GOING UP AND DOWN STAIRS.
If PC is on a stair, generate a new dungeon
and place the PC on the OPPOSITE stair type.

Currently, traveling to a new dungeon may still result in 
instant death if you're unlucky lmao.
*/
void handle_stairs(Dungeon *d, int direction) {
    char current_tile = d->player.prev_char;
    char target_stair = (direction == 1) ? '<' : '>';
    
    if (current_tile == target_stair) {
        d->dungeon[d->player.y][d->player.x].value = d->player.prev_char;
        destroy_dungeon(d);
        generate_dungeon(d, false);
        d->level += direction;

        //reset PC memory for new level
        for (int y = 0; y < BOARD_HEIGHT; ++y) {
            for (int x = 0; x < BOARD_WIDTH; ++x) {
                d->player.memory[y][x] = ' '; // Clear memory
            }
        }
        

        // Ensure the player is placed on the opposite stair type
        char opposite_stair = (target_stair == '<') ? '>' : '<';
        Stair *stairs = (opposite_stair == '<') ? d->up_stairs : d->down_stairs;
        int num_stairs = (opposite_stair == '<') ? d->num_up_stairs : d->num_down_stairs;
        
        if (num_stairs > 0) {
            int idx = rand() % num_stairs;
            d->player.x = stairs[idx].x;
            d->player.y = stairs[idx].y;
            d->player.prev_char = opposite_stair;
            if (d->dungeon[d->player.y][d->player.x].value == opposite_stair)
                d->dungeon[d->player.y][d->player.x].value = '@';
        }

        place_monsters(d, MIN_MONSTERS + rand() % (d->num_rooms));
        place_items(d, 10); // Place items on the new level
        run_pathfinding_methods(d);
    }
}
