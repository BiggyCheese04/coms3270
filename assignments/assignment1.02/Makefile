all: dungeon_generator save_load

dungeon_generator: dungeon_generator.c
	gcc dungeon_generator.c -o dungeon_generator -Wall -Werror

save_load: save_load.c
	gcc save_load.c -o save_load -Wall -Werror

clean:
	rm -f dungeon_generator save_load*~