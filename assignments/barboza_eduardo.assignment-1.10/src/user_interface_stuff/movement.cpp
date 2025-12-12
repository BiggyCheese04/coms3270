#include <cstdlib>
#include <algorithm>

#include "movement.h"
#include "../dungeon_related/dungeon.h"
#include "../utils_and_features/pathfinding.h"
#include "../dungeon_related/combat.h"

static void apply_terrain_effect(Dungeon *d)
{
    Cell &c = d->dungeon[d->player.y][d->player.x];
    switch (c.type) {
    case TERRAIN_LAVA:
        // 2–5 damage on entry
        d->player.hp -= (rand() % 4) + 2;
        break;

    case TERRAIN_GRAVITY_WELL: {
        // if any neighbor is also a well, pull you one step toward it
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (!dy && !dx) continue;
                int wx = d->player.x + dx;
                int wy = d->player.y + dy;
                if (wx >= 0 && wx < BOARD_WIDTH &&
                    wy >= 0 && wy < BOARD_HEIGHT &&
                    d->dungeon[wy][wx].type == TERRAIN_GRAVITY_WELL)
                {
                    int pullX = d->player.x + (dx > 0 ? 1 : dx < 0 ? -1 : 0);
                    int pullY = d->player.y + (dy > 0 ? 1 : dy < 0 ? -1 : 0);
                    if (pullX >= 0 && pullX < BOARD_WIDTH &&
                        pullY >= 0 && pullY < BOARD_HEIGHT &&
                        d->dungeon[pullY][pullX].hardness == 0)
                    {
                        // restore old cell
                        d->dungeon[d->player.y][d->player.x].value = d->player.prev_char;
                        // move PC
                        d->player.x = pullX;
                        d->player.y = pullY;
                        d->player.prev_char = d->dungeon[pullY][pullX].value;
                        d->dungeon[pullY][pullX].value = '@';
                    }
                    dy = dx = 2; // break both loops
                }
            }
        }
        break;
    }

    default:
        break;
    }
}


/*
PC MOVEMENT
- CURRENT VERSION USES ROUND BASED COMBAT
*/
void move_pc(Dungeon *d, int dx, int dy) {
    int nx = d->player.x + dx, ny = d->player.y + dy;
    if (nx < 0 || nx >= BOARD_WIDTH || ny < 0 || ny >= BOARD_HEIGHT) return;
    Cell *t = &d->dungeon[ny][nx];
    if (t->hardness) return;

    // attack‐on‐occupy
    for (int i = 0; i < d->num_monsters; ++i) {
      Monster &m = d->monsters[i];
      if (m.is_alive && m.x == nx && m.y == ny) {
        pc_attack(d, nx, ny);
        return;
      }
    }

    // move
    d->dungeon[d->player.y][d->player.x].value =
      resolve_terrain(d, d->player.x, d->player.y, d->player.prev_char);
    d->player.x = nx;
    d->player.y = ny;
    d->player.prev_char = t->value;
    d->dungeon[ny][nx].value = '@';

    // **NEW** apply any special terrain you landed on
    apply_terrain_effect(d);
}

/*
HANDLE GOING UP AND DOWN STAIRS.
If PC is on a stair, generate a new dungeon
and place the PC on the OPPOSITE stair type.

Currently, traveling to a new dungeon may still result in
instant death if you're unlucky lmao.
*/
void handle_stairs(Dungeon *d, int direction)
{
    char current_tile = d->player.prev_char;
    char target_stair = (direction == 1) ? '<' : '>';

    if (current_tile == target_stair)
    {
        d->dungeon[d->player.y][d->player.x].value = d->player.prev_char;
        destroy_dungeon(d);
        generate_dungeon(d, false);
        d->level += direction;

        // reset PC memory for new level
        for (int y = 0; y < BOARD_HEIGHT; ++y)
        {
            for (int x = 0; x < BOARD_WIDTH; ++x)
            {
                d->player.memory[y][x] = ' '; // Clear memory
            }
        }

        // Ensure the player is placed on the opposite stair type
        char opposite_stair = (target_stair == '<') ? '>' : '<';
        Stair *stairs = (opposite_stair == '<') ? d->up_stairs : d->down_stairs;
        int num_stairs = (opposite_stair == '<') ? d->num_up_stairs : d->num_down_stairs;

        if (num_stairs > 0)
        {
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

