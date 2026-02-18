#include <ncurses.h>
#include <stdio.h>

#define WIDTH 80
#define HEIGHT 25
#define SPEED_COUNT 7

void set_ncurses() {
    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);
    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_GREEN, COLOR_BLACK);
        init_pair(2, COLOR_CYAN, COLOR_BLACK);
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
        init_pair(4, COLOR_RED, COLOR_BLACK);
    }
}

int count_neighbors(int (*f)[WIDTH], int y, int x, int height, int width) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx || dy) n += f[(y + dy + height) % height][(x + dx + width) % width];
        }
    }
    return n;
}

void update_field(int (*f)[WIDTH], int (*nf)[WIDTH], int height, int width) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int n = count_neighbors(f, y, x, height, width);
            nf[y][x] = (f[y][x] ? (n == 2 || n == 3) : (n == 3));
        }
    }
}

void copy_field(int (*dest)[WIDTH], int (*src)[WIDTH], int height, int width) {
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) dest[y][x] = src[y][x];
}

void draw_field(int (*f)[WIDTH], int spd, int width, int height, int delays[], char *speed_names[]) {
    (void)delays;
    clear();
    int total = 0;

    // рамка
    mvaddch(0, 0, ACS_ULCORNER);
    mvaddch(0, width + 1, ACS_URCORNER);
    mvaddch(height + 1, 0, ACS_LLCORNER);
    mvaddch(height + 1, width + 1, ACS_LRCORNER);
    mvhline(0, 1, ACS_HLINE, width);
    mvhline(height + 1, 1, ACS_HLINE, width);
    mvvline(1, 0, ACS_VLINE, height);
    mvvline(1, width + 1, ACS_VLINE, height);

    // поле
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            attron(COLOR_PAIR(1));
            mvaddch(y + 1, x + 1, f[y][x] ? '#' : ' ');
            attroff(COLOR_PAIR(1));
            total += f[y][x];
        }
    }

    if (freopen("/dev/tty", "r", stdin) == NULL) {
        perror("Failed to reopen stdin");
    }

    attron(COLOR_PAIR(2));
    mvprintw(height + 2, 2, "Speed: %s (A/Z to change)", speed_names[spd]);
    mvprintw(height + 2, 40, "Alive cells: %d", total);
    attroff(COLOR_PAIR(2));

    attron(COLOR_PAIR(4));
    mvprintw(height + 4, 2, "Press Space to exit");
    attroff(COLOR_PAIR(4));

    refresh();
}

void read_field_from_stdin(int (*f)[WIDTH], int height, int width) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int c = fgetc(stdin);
            if (c == EOF) {
                f[y][x] = 0;  // при EOF просто ставим 0
            } else {
                f[y][x] = (c == '*' || c == '#' || c == '1');
            }
        }
        int tmp;
        while ((tmp = fgetc(stdin)) != '\n' && tmp != EOF);  // пропуск оставшихся символов строки
    }
}

int main(void) {
    set_ncurses();

    int field[HEIGHT][WIDTH] = {{0}}, new_field[HEIGHT][WIDTH] = {{0}};
    int delays[SPEED_COUNT] = {1000, 800, 400, 200, 50, 20, 5};
    char *speed_names[SPEED_COUNT] = {"Very Slow", "Slow",  "Medium",        "Fast",
                                      "Very Fast", "Ultra", "Speed of Light"};

    int speed_mode = 1;
    int delay = delays[speed_mode];
    int quit = 0;

    read_field_from_stdin(field, HEIGHT, WIDTH);

    while (!quit) {
        draw_field(field, speed_mode, WIDTH, HEIGHT, delays, speed_names);
        int ch = getch();
        if (ch != ERR) {
            if (ch == 'a' || ch == 'A') {
                if (speed_mode < SPEED_COUNT - 1) speed_mode++;
            } else if (ch == 'z' || ch == 'Z') {
                if (speed_mode > 0) speed_mode--;
            } else if (ch == ' ') {
                quit = 1;
            }
            delay = delays[speed_mode];
        }

        napms(50);
        delay -= 50;
        if (delay <= 0) {
            update_field(field, new_field, HEIGHT, WIDTH);
            copy_field(field, new_field, HEIGHT, WIDTH);
            delay = delays[speed_mode];
        }
    }

    endwin();
    return 0;
}