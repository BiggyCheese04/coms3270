#include <ncurses.h>
#include "ui.h"
#include <stdlib.h>

void init_ui() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    use_default_colors();
    init_pair(1, COLOR_GREEN, -1);    // Floor
    init_pair(2, COLOR_YELLOW, -1);   // Player character / Victory text
    init_pair(3, COLOR_RED, -1);      // Monsters / Death text
    init_pair(4, COLOR_BLUE, -1);     // Corridors
    init_pair(5, COLOR_MAGENTA, -1);  // Stairs
    init_pair(6, COLOR_WHITE, -1);    // Borders and default text
}

void draw_game(Dungeon *d, bool show_monster_list, int offset) {
    clear();
    attron(COLOR_PAIR(6));
    mvhline(0, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(6));
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        attron(COLOR_PAIR(6));
        mvaddch(y + 1, 0, '|');
        mvaddch(y + 1, BOARD_WIDTH + 1, '|');
        attroff(COLOR_PAIR(6));
        for (int x = 0; x < BOARD_WIDTH; x++) {
            char cell = d->dungeon[y][x].value;
            if (cell == '.') {
                attron(COLOR_PAIR(1));
            } else if (cell == '@') {
                attron(COLOR_PAIR(2));
            } else if ((cell >= '0' && cell <= '9') || (cell >= 'a' && cell <= 'z')) {
                attron(COLOR_PAIR(3));
            } else if (cell == '#') {
                attron(COLOR_PAIR(4));
            } else if (cell == '<' || cell == '>') {
                attron(COLOR_PAIR(5));
            }
            mvaddch(y + 1, x + 1, cell);
            attroff(COLOR_PAIR(1) | COLOR_PAIR(2) | COLOR_PAIR(3) | COLOR_PAIR(4) | COLOR_PAIR(5));
        }
    }
    attron(COLOR_PAIR(6));
    mvhline(BOARD_HEIGHT + 1, 0, '-', BOARD_WIDTH + 2);
    attroff(COLOR_PAIR(6));
    
    // If monster list mode is active, use its own display.
    if (show_monster_list) {
        draw_monster_list(d, offset);
    } else {
        mvprintw(24, 0, "Floor Level: %d | Monsters Remaining: %d", d->level, count_alive_monsters(d));
    }
    refresh();
}

void draw_monster_list(Dungeon *d, int offset) {
    clear();
    int list_top = 3;
    int list_bottom = LINES - 6;
    int max_lines = list_bottom - list_top + 1;
    attron(A_BOLD);
    mvprintw(1, (COLS - 12) / 2, "MONSTER LIST");
    for (int x = 10; x < COLS - 10; x++) {
        mvaddch(list_top - 1, x, '-');
        mvaddch(list_bottom + 1, x, '-');
    }
    attroff(A_BOLD);
    
    int y = list_top;
    for (int i = offset; i < d->num_monsters && i < offset + max_lines; i++) {
        Monster *m = &d->monsters[i];
        if (!m->is_alive) continue;
        int dx = m->x - d->player.x;
        int dy = m->y - d->player.y;
        // Print monster symbol in red.
        attron(COLOR_PAIR(3));
        mvprintw(y, 12, "%c", m->type);
        attroff(COLOR_PAIR(3));
        // Print the rest of the line in default color.
        mvprintw(y, 14, ": %2d %s and %2d %s", 
                  abs(dy), dy > 0 ? "south" : "north",
                  abs(dx), dx > 0 ? "east" : "west");
        y++;
    }
    mvprintw(list_bottom + 2, 12, "Use arrows to scroll, ESC to exit");
    mvprintw(list_bottom + 3, 12, "Monsters Remaining: %d", count_alive_monsters(d));
}

void draw_game_over(bool victory, Dungeon *d) {
    clear();
    if (victory) {
        attron(COLOR_PAIR(2) | A_BOLD);
        mvprintw(LINES/2, (COLS - 28) / 2, "VICTORY! All monsters defeated!");
        attroff(COLOR_PAIR(2) | A_BOLD);
    } else {
        attron(COLOR_PAIR(3) | A_BOLD);
        mvprintw(LINES/2, (COLS - 21) / 2, "YOU DIED! Game Over!");
        attroff(COLOR_PAIR(3) | A_BOLD);
    }
    refresh();
    napms(2000); // Pause to let player see the message.
}

void cleanup_ui() {
    endwin();
}
