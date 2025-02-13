#include <stdlib.h>
#include <stdio.h>
#include <string.h>
//#include <stdint.h>
//#include <winsock2.h>
#include "dungeon.h"

#include <stdint.h>

#if defined(_WIN32)
    #include <intrin.h>
    #define htobe16(x) _byteswap_ushort(x)
    #define htobe32(x) _byteswap_ulong(x)
    #define htobe64(x) _byteswap_uint64(x)

    #define be16toh(x) _byteswap_ushort(x)
    #define be32toh(x) _byteswap_ulong(x)
    #define be64toh(x) _byteswap_uint64(x)

#else
    #include <endian.h>
#endif


// #ifdef __linux__
// #include <endian.h>
// #endif

// #ifdef _WIN32
// #include <intrin.h>
// #define htobe16(x) _byteswap_ushort(x)
// #define htobe32(x) _byteswap_ulong(x)
// #define htobe64(x) _byteswap_uint64(x)

// #define be16toh(x) _byteswap_ushort(x)
// #define be32toh(x) _byteswap_ulong(x)
// #define be64toh(x) _byteswap_uint64(x)
// #endif

#

char* get_save_path() {
    char *home_dir = getenv("HOME");
    if (!home_dir) {
        fprintf(stderr, "HOME environment variable not set\n");
        return NULL;
    }

    char *path = malloc(strlen(home_dir) + strlen(SAVE_PATH) + 1);
    if (!path) {
        fprintf(stderr, "Failed to allocate memory for path\n");
        return NULL;
    }

    strcpy(path, home_dir);
    strcat(path, SAVE_PATH);
    return path;
}

int save_dungeon(Dungeon *d) {
    char *path = get_save_path();
    if (!path) return -1;

    FILE *file = fopen(path, "wb");
    if (!file) {
        perror("Failed to open file for writing");
        free(path);
        return -1;
    }

    // Write file marker
    fwrite(FILE_MARKER, sizeof(char), 12, file);

    // Write version (big-endian)
    uint32_t version = htobe32(VERSION);
    fwrite(&version, sizeof(uint32_t), 1, file);

    // Placeholder for file size
    uint32_t file_size = 0;
    long file_size_pos = ftell(file);
    fwrite(&file_size, sizeof(uint32_t), 1, file);

    // Write player position (2 bytes)
    uint8_t player_pos[2] = { (uint8_t)d->player.x, (uint8_t)d->player.y };
    fwrite(player_pos, sizeof(uint8_t), 2, file);

    // Write dungeon hardness (80x21 grid)
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            uint8_t hardness = (uint8_t)d->dungeon[i][j].hardness;
            fwrite(&hardness, sizeof(uint8_t), 1, file);
        }
    }

    // Write number of rooms (big-endian)
    uint16_t num_rooms = htobe16((uint16_t)d->num_rooms);
    fwrite(&num_rooms, sizeof(uint16_t), 1, file);

    // Write room data (4 bytes each)
    for (int r = 0; r < d->num_rooms; r++) {
        uint8_t room_data[4] = {
            (uint8_t)d->rooms[r].x, 
            (uint8_t)d->rooms[r].y,
            (uint8_t)d->rooms[r].width,
            (uint8_t)d->rooms[r].height
        };
        fwrite(room_data, sizeof(uint8_t), 4, file);
    }

    // Write number of upward staircases
    uint16_t num_up_stairs = htobe16((uint16_t)d->num_up_stairs);
    fwrite(&num_up_stairs, sizeof(uint16_t), 1, file);

    // Write upward staircase positions (x, y)
    for (int i = 0; i < d->num_up_stairs; i++) {
        uint8_t up_stair_data[2] = { (uint8_t)d->up_stairs[i].x, (uint8_t)d->up_stairs[i].y };
        fwrite(up_stair_data, sizeof(uint8_t), 2, file);
    }

    // Write number of downward staircases
    uint16_t num_down_stairs = htobe16((uint16_t)d->num_down_stairs);
    fwrite(&num_down_stairs, sizeof(uint16_t), 1, file);

    // Write downward staircase positions (x, y)
    for (int i = 0; i < d->num_down_stairs; i++) {
        uint8_t down_stair_data[2] = { (uint8_t)d->down_stairs[i].x, (uint8_t)d->down_stairs[i].y };
        fwrite(down_stair_data, sizeof(uint8_t), 2, file);
    }

    // Update file size
    long end_pos = ftell(file);
    file_size = htobe32((uint32_t)(end_pos - file_size_pos - sizeof(uint32_t)));
    fseek(file, file_size_pos, SEEK_SET);
    fwrite(&file_size, sizeof(uint32_t), 1, file);

    fclose(file);
    free(path);
    return 0;
}

int load_dungeon(Dungeon *d) {
    char *path = get_save_path();
    if (!path) return -1;
    printf("Loading dungeon from %s\n", path);

    FILE *file = fopen(path, "rb");
    if (!file) {
        free(path);
        return -1;
    }

    // Read file marker
    char file_marker[13];
    fread(file_marker, sizeof(char), 12, file);
    file_marker[12] = '\0';
    if (strcmp(file_marker, FILE_MARKER) != 0) {
        fclose(file);
        free(path);
        return -1;
    }
    //printf("File marker: %s\n", file_marker);

    // Read version (big-endian)
    uint32_t version;
    fread(&version, sizeof(uint32_t), 1, file);
    version = be32toh(version);
    if (version != 0) {
        fclose(file);
        free(path);
        return -1;
    }
    //printf("Version: %u\n", version);

    // Read file size
    uint32_t file_size;
    fread(&file_size, sizeof(uint32_t), 1, file);
    file_size = be32toh(file_size);
    //printf("File size: %u\n", file_size);

    // Read player position
    uint8_t player_pos[2];
    fread(player_pos, sizeof(uint8_t), 2, file);
    d->player.x = player_pos[0];
    d->player.y = player_pos[1];
    //printf("Player position: (%d, %d)\n", d->player.x, d->player.y);

    // Read dungeon hardness
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            uint8_t hardness;
            fread(&hardness, sizeof(uint8_t), 1, file);
            d->dungeon[i][j].hardness = hardness;
            d->dungeon[i][j].value = ' '; // Initialize value to space
            //printf("Hardness at (%d, %d): %d\n", i, j, d->dungeon[i][j].hardness);
        }
    }

    // Read number of rooms
    uint16_t num_rooms;
    fread(&num_rooms, sizeof(uint16_t), 1, file);
    d->num_rooms = be16toh(num_rooms);
    //printf("Number of rooms: %d\n", d->num_rooms);

    // Read room data
    for (int r = 0; r < d->num_rooms; r++) {
        uint8_t room_data[4];
        fread(room_data, sizeof(uint8_t), 4, file);
        d->rooms[r].x = room_data[0];
        d->rooms[r].y = room_data[1];
        d->rooms[r].width = room_data[2];
        d->rooms[r].height = room_data[3];
        //printf("Room %d: (%d, %d), width: %d, height: %d\n", r, d->rooms[r].x, d->rooms[r].y, d->rooms[r].width, d->rooms[r].height);
        for (int i = d->rooms[r].y; i < d->rooms[r].y + d->rooms[r].height; i++) {
            for (int j = d->rooms[r].x; j < d->rooms[r].x + d->rooms[r].width; j++) {
                d->dungeon[i][j].value = '.'; // Mark as part of a room
                d->dungeon[i][j].hardness = 0;
            }
        }
    }

    // Read number of upward staircases
    uint16_t num_up_stairs;
    fread(&num_up_stairs, sizeof(uint16_t), 1, file);
    d->num_up_stairs = be16toh(num_up_stairs);
    //printf("Number of up stairs: %d\n", d->num_up_stairs);

    // Read upward staircase positions
    for (int i = 0; i < d->num_up_stairs; i++) {
        uint8_t up_stair_data[2];
        fread(up_stair_data, sizeof(uint8_t), 2, file);
        d->up_stairs[i].x = up_stair_data[0];
        d->up_stairs[i].y = up_stair_data[1];
        d->dungeon[d->up_stairs[i].y][d->up_stairs[i].x].value = '<'; //place up stairs
        //printf("Up stair %d: (%d, %d)\n", i, d->up_stairs[i].x, d->up_stairs[i].y);
    }

    // Read number of downward staircases
    uint16_t num_down_stairs;
    fread(&num_down_stairs, sizeof(uint16_t), 1, file);
    d->num_down_stairs = be16toh(num_down_stairs);
   // printf("Number of down stairs: %d\n", d->num_down_stairs);

    // Read downward staircase positions
    for (int i = 0; i < d->num_down_stairs; i++) {
        uint8_t down_stair_data[2];
        fread(down_stair_data, sizeof(uint8_t), 2, file);
        d->down_stairs[i].x = down_stair_data[0];
        d->down_stairs[i].y = down_stair_data[1];
        d->dungeon[d->down_stairs[i].y][d->down_stairs[i].x].value = '>'; //place down stairs
        //printf("Down stair %d: (%d, %d)\n", i, d->down_stairs[i].x, d->down_stairs[i].y);
    }

    //Place corridors. Any remaining hardness 0 cell that isn't a room or stair is a corridor
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (d->dungeon[i][j].hardness == 0 && d->dungeon[i][j].value == ' ') {
                d->dungeon[i][j].value = '#'; // Corridor
            }
        }
    }

    //place player
    d->dungeon[d->player.y][d->player.x].value = '@';

    fclose(file);
    free(path);
    return 0;
}
