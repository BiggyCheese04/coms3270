#ifndef UI_H
#define UI_H

#include <string>

#include "../dungeon_related/dungeon.h"



void init_ui();
void cleanup_ui();

void draw_game(Dungeon *d, bool show_monster_list, int monster_list_offset);
void draw_monster_list(Dungeon *d, int offset);
void draw_game_over(bool victory, Dungeon *d);
void draw_monster_info(Monster *m);

void set_message(const std::string &msg);

#endif