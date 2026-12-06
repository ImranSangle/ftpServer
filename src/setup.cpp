#include <ncurses/ncurses.h>
#include <string>
#include <unistd.h>
#include <vector>

#include "config.h"
#include "sockets.h"

enum OPTION {
    IP_ADDRESS,
    PORT,
    PASSIVE_PORT,
    USERS,
    EXIT
};

static std::string selector(const char* title, const std::vector<std::string>& list) {

    int termH, termW;
    getmaxyx(stdscr, termH, termW);

    int winH = 12, winW = 44;
    int startY = (termH - winH) / 2;
    int startX = (termW - winW) / 2;
    WINDOW* win = newwin(winH, winW, startY, startX);
    keypad(win, TRUE);

    bool running = true;

    int highlight = 0;
    int numOptions = list.size();
    std::string selected;

    while (running) {
        werase(win);
        box(win, 0, 0);
        mvwprintw(win, 0, 3, "%s", title);

        for (int i = 0; i < numOptions; i++) {
            if (highlight == i) {
                wattron(win, A_REVERSE);
            }
            mvwprintw(win, i + 2, 3, "%-36s", list[i].c_str());
            if (highlight == i) {
                wattroff(win, A_REVERSE);
            }
        }

        mvwprintw(win, winH - 2, 3, "Up/Down: move, Enter: select, Q: quit");

        wrefresh(win);

        int ch = wgetch(win);
        switch (ch) {
        case KEY_UP:
            highlight = (highlight - 1 + numOptions) % numOptions;
            break;
        case KEY_DOWN:
            highlight = (highlight + 1) % numOptions;
            break;
        case 10:
        case ' ':
            delwin(win);
            return list[highlight];
        case 'q':
            running = false;
            break;
        }
    }

    delwin(win);
    return "";
};

void setup(Config& r_config) {

    initscr();
    cbreak();
    noecho();
    curs_set(0);

    int termH, termW;
    getmaxyx(stdscr, termH, termW);

    int winH = 12, winW = 44;
    int startY = (termH - winH) / 2;
    int startX = (termW - winW) / 2;

    WINDOW* win = newwin(winH, winW, startY, startX);
    keypad(win, TRUE);

    int highlight = 0;
    const int numOptions = 5;
    bool running = true;

    while (running) {
        werase(win);                        // Clear window buffer
        box(win, 0, 0);                     // Draw border
        mvwprintw(win, 0, 2, " Settings "); // Window title

        // Build display strings dynamically based on current state
        std::vector<std::string> items = {"Ip Adddress : " + r_config.ipAddress,
                                          "Port : " + r_config.port, "Passive Ports : " + r_config.passive_port_start + "-" + r_config.passive_port_end,
                                          "Users : Click to edit",
                                          "Save & Exit"};

        // Render each menu option
        for (int i = 0; i < numOptions; ++i) {
            if (i == highlight) {
                wattron(win, A_REVERSE); // Highlight active row
            }
            mvwprintw(win, i + 2, 3, "%-36s", items[i].c_str());
            if (i == highlight) {
                wattroff(win, A_REVERSE);
            }
        }

        // Footer instructions
        mvwprintw(win, winH - 2, 3, "Up/Down: Move | Enter: Edit | Q: Quit");
        wrefresh(win); // Push window updates to screen

        int ch = wgetch(win);
        switch (ch) {
        case KEY_UP:
            highlight = (highlight - 1 + numOptions) % numOptions;
            break;
        case KEY_DOWN:
            highlight = (highlight + 1) % numOptions;
            break;
        case KEY_LEFT:
            break;
        case KEY_RIGHT:
            break;
        case 10: // Enter key
        case ' ':
            if (highlight == EXIT)
                running = false;

            if (highlight == IP_ADDRESS) {
                r_config.ipAddress = selector(" IP Address ", get_interface_info());
            }

            if (highlight == USERS) {
                std::vector<std::string> users = {"user1", "user2", "user3", "user4", "user5"};
                selector(" Users ", users);
            }
            break;
        case 27: // ESC key
        case 'q':
            running = false;
            break;
        }
    }

    delwin(win);
    endwin();
    return;
}
