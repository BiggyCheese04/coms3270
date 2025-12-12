#include "input.h"

Action handle_input(int ch) {
    switch(ch) {
        case 'y': case '7': case KEY_HOME: 
            return MOVE_NW;
        case 'k': case '8': case KEY_UP:   
            return MOVE_N;
        case 'u': case '9': case KEY_PPAGE: 
            return MOVE_NE;
        case 'l': case '6': case KEY_RIGHT: 
            return MOVE_E;
        case 'n': case '3': case KEY_NPAGE: 
            return MOVE_SE;
        case 'j': case '2': case KEY_DOWN:  
            return MOVE_S;
        case 'b': case '1': case KEY_END:   
            return MOVE_SW;
        case 'h': case '4': case KEY_LEFT:  
            return MOVE_W;
        case '5': case ' ': case '.':       
            return REST;
        case '>': 
            return STAIRS_DOWN;
        case '<': 
            return STAIRS_UP;
        case 'm': 
            return TOGGLE_MONSTER_LIST;
        case 'Q': 
            return QUIT_GAME;
        case 'f':
            return FOG_TOGGLE; // Toggle fog of war
        case 'g': 
            return TELEPORT; // Teleport to a specific location
        case 'r':
            return TELEPORT_RANDOM; // Teleport to a random location
        default:
            return NO_ACTION;
    }
}
