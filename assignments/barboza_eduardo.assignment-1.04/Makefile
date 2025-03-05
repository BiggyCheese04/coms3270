all: roguelike_game

roguelike_game: src/main.c src/dungeon_related/dungeon_generator.c src/utils_and_features/save_load.c src/utils_and_features/minHeap.c src/dungeon_related/scary_monsters.c src/utils_and_features/pathfinding.c 
	gcc src/main.c src/dungeon_related/dungeon_generator.c src/utils_and_features/save_load.c src/utils_and_features/minHeap.c src/dungeon_related/scary_monsters.c src/utils_and_features/pathfinding.c -o roguelike_game -Wall -Werror

clean:
	rm -f roguelike_game