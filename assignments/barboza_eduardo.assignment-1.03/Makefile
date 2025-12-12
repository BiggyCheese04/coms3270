all: roguelike_game

roguelike_game: src/main.c src/dungeon_related/dungeon_generator.c src/utils_and_features/save_load.c
	gcc src/main.c src/dungeon_related/dungeon_generator.c src/utils_and_features/save_load.c -o roguelike_game -Wall -Werror

clean:
	rm -f roguelike_game