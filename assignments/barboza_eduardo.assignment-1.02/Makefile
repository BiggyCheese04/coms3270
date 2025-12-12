all: roguelike_game

roguelike_game: main.c dungeon_generator.c save_load.c
	gcc main.c dungeon_generator.c save_load.c -o roguelike_game -Wall -Werror

clean:
	rm -f roguelike_game