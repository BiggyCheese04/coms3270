#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <endian.h>
#include "../dungeon_related/dungeon.h"

/*
* This file handles the saving and loading of our dungeon. 
* We read a binary file when loading, and write a binary file when saving.
*/


// our silly method for retriving the save path
// we use getenv to get the home directory of the user
char* get_save_path() {
    char *home_dir = getenv("HOME");
    if (!home_dir) {
        fprintf(stderr, "HOME environment variable not set\n");
        return nullptr;
    }
    char *path = (char*)malloc(strlen(home_dir) + strlen(SAVE_PATH) + 1);
    if (!path) {
        fprintf(stderr, "Failed to allocate memory for path\n");
        return nullptr;
    }
    strcpy(path, home_dir);
    strcat(path, SAVE_PATH);
    return path;
}

//save the current dungeon to a file
int save_dungeon(Dungeon *d) {
    char *path = get_save_path();
    if (!path) return -1;
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror("Failed to open file for writing");
        free(path);
        return -1;
    }
    //write file marker (12 bytes)
    fwrite(FILE_MARKER, sizeof(char), 12, file);

    //write version (big-endian, 4 bytes)
    uint32_t version = htobe32(VERSION);
    fwrite(&version, sizeof(uint32_t), 1, file);

    //write placeholder for file size (4 bytes)
    uint32_t file_size = 0;
    long file_size_pos = ftell(file);
    fwrite(&file_size, sizeof(uint32_t), 1, file);

    //write player position (2 bytes)
    uint8_t player_pos[2] = { (uint8_t)d->player.x, (uint8_t)d->player.y };
    fwrite(player_pos, sizeof(uint8_t), 2, file);

    //write dungon hardness (BOARD_WIDTH * BOARD_HEIGHT bytes)
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            uint8_t hardness = (uint8_t)d->dungeon[i][j].hardness;
            fwrite(&hardness, sizeof(uint8_t), 1, file);
        }
    }

    // write number of rooms (2 bytes, big-endian)
    uint16_t num_rooms = htobe16((uint16_t)d->num_rooms);
    fwrite(&num_rooms, sizeof(uint16_t), 1, file);

    // write room data (4 bytes per room: x, y, width, height)
    for (int r = 0; r < d->num_rooms; r++) {
        uint8_t room_data[4] = {
            (uint8_t)d->rooms[r].x,
            (uint8_t)d->rooms[r].y,
            (uint8_t)d->rooms[r].width,
            (uint8_t)d->rooms[r].height
        };
        fwrite(room_data, sizeof(uint8_t), 4, file);
    }

    // write number of up stairs (2 bytes, big-endian)
    uint16_t num_up_stairs = htobe16((uint16_t)d->num_up_stairs);
    fwrite(&num_up_stairs, sizeof(uint16_t), 1, file);

    // write up stair data (2 bytes per stair: x, y)
    for (int i = 0; i < d->num_up_stairs; i++) {
        uint8_t up_stair_data[2] = { (uint8_t)d->up_stairs[i].x, (uint8_t)d->up_stairs[i].y };
        fwrite(up_stair_data, sizeof(uint8_t), 2, file);
    }

    // write number of down stairs (2 bytes, big-endian)
    uint16_t num_down_stairs = htobe16((uint16_t)d->num_down_stairs);
    fwrite(&num_down_stairs, sizeof(uint16_t), 1, file);

    // write down stair data (2 bytes per stair: x, y)
    for (int i = 0; i < d->num_down_stairs; i++) {
        uint8_t down_stair_data[2] = { (uint8_t)d->down_stairs[i].x, (uint8_t)d->down_stairs[i].y };
        fwrite(down_stair_data, sizeof(uint8_t), 2, file);
    }

    //update the file size (calculate bytes written after the placeholder)
    long end_pos = ftell(file);
    file_size = htobe32((uint32_t)(end_pos - file_size_pos - sizeof(uint32_t)));
    fseek(file, file_size_pos, SEEK_SET);
    fwrite(&file_size, sizeof(uint32_t), 1, file);
    fclose(file);
    free(path);
    return 0;
}

// Load the dungeon from a file
int load_dungeon(Dungeon *d) {
    char *path = get_save_path();
    if (!path) return -1;
    printf("Loading dungeon from %s\n", path);
    printf(".....\n");

    FILE *file = fopen(path, "rb");
    if (!file) {
        free(path);
        return -1;
    }

    // Read file marker (12 bytes)
    char file_marker[13];
    fread(file_marker, sizeof(char), 12, file);
    file_marker[12] = '\0';
    if (strcmp(file_marker, FILE_MARKER) != 0) {
        fclose(file);
        free(path);
        return -1;
    }

    // Read version (4 bytes, big-endian)
    uint32_t version;
    fread(&version, sizeof(uint32_t), 1, file);
    version = be32toh(version);
    if (version != 0) {
        fclose(file);
        free(path);
        return -1;
    }

    // Read file size (4 bytes, big-endian)
    uint32_t file_size;
    fread(&file_size, sizeof(uint32_t), 1, file);
    file_size = be32toh(file_size);

    //read player position (2 bytes)
    uint8_t player_pos[2];
    fread(player_pos, sizeof(uint8_t), 2, file);
    d->player.x = player_pos[0];
    d->player.y = player_pos[1];

    //read dungeon hardness
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            uint8_t hardness;
            fread(&hardness, sizeof(uint8_t), 1, file);
            d->dungeon[i][j].hardness = hardness;
            d->dungeon[i][j].value = ' ';   //initialize value to space
        }
    }

    //read number of rooms (2 bytes, big-endian)
    uint16_t num_rooms;
    fread(&num_rooms, sizeof(uint16_t), 1, file);
    num_rooms = be16toh(num_rooms);
    d->num_rooms = num_rooms;
    //printf("Number of rooms: %d\n", d->num_rooms);


    //allocate memory for rooms dynamically
    d->rooms = (Room*)malloc(d->num_rooms * sizeof(Room));
    if (!d->rooms) {
        perror("Failed to allocate memory for rooms (load)");
        fclose(file);
        free(path);
        return -1;
    }
    // read room data and carve rooms into dungoen grid
    for (int r = 0; r < d->num_rooms; r++) {
        uint8_t room_data[4];
        fread(room_data, sizeof(uint8_t), 4, file);
        d->rooms[r].x = room_data[0];
        d->rooms[r].y = room_data[1];
        d->rooms[r].width = room_data[2];
        d->rooms[r].height = room_data[3];
        for (int i = d->rooms[r].y; i < d->rooms[r].y + d->rooms[r].height; i++) {
            for (int j = d->rooms[r].x; j < d->rooms[r].x + d->rooms[r].width; j++) {
                d->dungeon[i][j].value = '.';
                d->dungeon[i][j].hardness = 0;
            }
        }
    }
    d->current_room_count = d->num_rooms;

    // Read number of upward staircases (2 bytes, big-endian)
    uint16_t num_up_stairs;
    fread(&num_up_stairs, sizeof(uint16_t), 1, file);
    num_up_stairs = be16toh(num_up_stairs);
    d->num_up_stairs = num_up_stairs;

    //allocate memory for up stairs
    d->up_stairs = (Stair*)malloc(d->num_up_stairs * sizeof(Stair));
    if (!d->up_stairs) {
        perror("Failed to allocate memory for up stairs (load)");
        fclose(file);
        free(path);
        return -1;
    }
    for (int i = 0; i < d->num_up_stairs; i++) {
        uint8_t stair_data[2];
        fread(stair_data, sizeof(uint8_t), 2, file);
        d->up_stairs[i].x = stair_data[0];
        d->up_stairs[i].y = stair_data[1];
        d->up_stairs[i].type = '<';
        d->dungeon[d->up_stairs[i].y][d->up_stairs[i].x].value = '<';
    }

    // Read number of downward staircases (2 bytes, big-endian)
    uint16_t num_down_stairs;
    fread(&num_down_stairs, sizeof(uint16_t), 1, file);
    num_down_stairs = be16toh(num_down_stairs);
    d->num_down_stairs = num_down_stairs;

    // allocate memory for down stairs
    d->down_stairs = (Stair*)malloc(d->num_down_stairs * sizeof(Stair));
    if (!d->down_stairs) {
        perror("Failed to allocate memory for down stairs (load)");
        fclose(file);
        free(path);
        return -1;
    }

    for (int i = 0; i < d->num_down_stairs; i++) {
        uint8_t stair_data[2];
        fread(stair_data, sizeof(uint8_t), 2, file);
        d->down_stairs[i].x = stair_data[0];
        d->down_stairs[i].y = stair_data[1];
        d->down_stairs[i].type = '>';
        d->dungeon[d->down_stairs[i].y][d->down_stairs[i].x].value = '>';
    }

    //mark remaining corridors (cells with hardness 0 and no assigned symbol)
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (d->dungeon[i][j].hardness == 0 && d->dungeon[i][j].value == ' ')
                d->dungeon[i][j].value = '#';
        }
    }

    // Place the player in the loaded dungeon
    d->dungeon[d->player.y][d->player.x].value = '@';
    
    fclose(file);
    free(path);
    return 0;
}
