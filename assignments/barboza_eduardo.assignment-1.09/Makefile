all: roguelike_game

roguelike_game: src/main.cpp src/dungeon_related/dungeon_generator.cpp src/utils_and_features/save_load.cpp src/utils_and_features/minHeap.cpp src/dungeon_related/scary_monsters.cpp src/utils_and_features/pathfinding.cpp src/user_interface_stuff/ui.cpp src/user_interface_stuff/input.cpp src/user_interface_stuff/movement.cpp src/utils_and_features/globals.cpp src/parsing/monster_parsing.cpp src/parsing/item_parsing.cpp src/dungeon_related/item_instance.cpp src/dungeon_related/inventory.cpp src/dungeon_related/equipment.cpp src/dungeon_related/combat.cpp
	g++ -g src/main.cpp src/dungeon_related/dungeon_generator.cpp src/utils_and_features/save_load.cpp src/utils_and_features/minHeap.cpp src/dungeon_related/scary_monsters.cpp src/utils_and_features/pathfinding.cpp src/user_interface_stuff/ui.cpp src/user_interface_stuff/input.cpp src/user_interface_stuff/movement.cpp src/utils_and_features/globals.cpp src/parsing/monster_parsing.cpp src/parsing/item_parsing.cpp src/dungeon_related/item_instance.cpp src/dungeon_related/inventory.cpp src/dungeon_related/equipment.cpp src/dungeon_related/combat.cpp -o roguelike_game -Wall -Werror -lncurses

clean:
	rm -f roguelike_game

clobber:
	rm -f *.o *.log core