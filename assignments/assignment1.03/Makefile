all: roguelike_game

roguelike_game: src/main.c src/dungeon_generator.c src/save_load.c
	gcc src/main.c src/dungeon_generator.c src/save_load.c -o roguelike_game -Wall -Werror

clean:
	rm -f roguelike_game