// File: movement.c
#include "movement.h"
#include "../dungeon_related/dungeon.h"
#include "../utils_and_features/pathfinding.h"
#include <stdlib.h>

void move_pc(Dungeon *d, int dx, int dy) {
    int new_x = d->player.x + dx;
    int new_y = d->player.y + dy;
    
    if (new_x < 0 || new_x >= BOARD_WIDTH ||
        new_y < 0 || new_y >= BOARD_HEIGHT)
        return;
    
    Cell *target = &d->dungeon[new_y][new_x];
    
    // Only move if the target cell is passable.
    if (target->hardness == 0) {
        // Use collision helper to resolve any monster collisions at the new cell.
        // Passing NULL as the exclude parameter ensures all monsters at (new_x, new_y) are processed.
        check_and_resolve_collision(d, new_x, new_y, NULL);
        
        // Restore the player's current cell to the correct underlying terrain.
        d->dungeon[d->player.y][d->player.x].value = 
            resolve_terrain(d, d->player.x, d->player.y, d->player.prev_char);
        
        // Update the player's position.
        d->player.x = new_x;
        d->player.y = new_y;
        
        // Save the target cell's current character before moving in.
        d->player.prev_char = target->value;
        
        // Place the PC's symbol.
        d->dungeon[new_y][new_x].value = '@';
    }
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
        
        char opposite_stair = (target_stair == '<') ? '>' : '<';
        Stair *stairs = (opposite_stair == '<') ? d->up_stairs : d->down_stairs;
        int num_stairs = (opposite_stair == '<') ? d->num_up_stairs : d->num_down_stairs;
        
        if (num_stairs > 0) {
            int idx = rand() % num_stairs;
            d->player.x = stairs[idx].x;
            d->player.y = stairs[idx].y;
            d->player.prev_char = opposite_stair;
            if (d->dungeon[d->player.y][d->player.x].value == opposite_stair) {
                d->dungeon[d->player.y][d->player.x].value = '@';
            }
        }
        
        place_monsters(d, MIN_MONSTERS + rand() % (d->num_rooms));
        run_pathfinding_methods(d);
    }
}
