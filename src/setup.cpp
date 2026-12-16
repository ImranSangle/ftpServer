#include <cstdint>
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
    SAVE_EXIT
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

#define NUMBER 0b10000000
#define PASSWORD 0b01000000

static std::vector<std::pair<std::string, std::pair<std::string, const uint8_t>>> input_box(const std::string& title, std::vector<std::pair<std::string, std::pair<std::string, const uint8_t>>> inputs) {

    auto unchanged_result = inputs;

    int termH, termW;
    getmaxyx(stdscr, termH, termW);

    int numOptions = inputs.size() + 1;
    int max_lvalue_size = 0;
    bool running = true;
    int highlightV = 0;
    int highlightH = 0;
    int ascii_filter_low = 32;
    int ascii_filter_high = 126;
    auto make_password_string_lambda = [](const std::string& l) {
        std::string result;
        for (int i = 0; i < l.size(); i++) {
            result.push_back('*');
        }
        return result;
    };

    for (int i = 0; i < inputs.size(); i++) {
        if (inputs[i].first.size() > max_lvalue_size)
            max_lvalue_size = inputs[i].first.size();
    }

    int winH = numOptions + 4, winW = 48;
    int startY = (termH - winH) / 2;
    int startX = (termW - winW) / 2;
    WINDOW* win = newwin(winH, winW, startY, startX);
    keypad(win, true);

    while (running) {
        // werase(win);
        box(win, 0, 0);
        mvwprintw(win, 0, 3, "%s", title.c_str());

        std::vector<std::string> items = {"[OK]", "[CANCEL]"};

        for (int i = 0; i < (numOptions - 1); i++) {

            int inputbox_size = winW - max_lvalue_size - 4;

            mvwprintw(win, i + 2, 2, "%s", inputs[i].first.c_str());

            if (highlightV == i)
                wattron(win, A_REVERSE);
            mvwprintw(win, i + 2, max_lvalue_size + 2, ("%-" + std::to_string(inputbox_size) + "s").c_str(), inputs[i].second.second & PASSWORD ? make_password_string_lambda(inputs[i].second.first).c_str() : inputs[i].second.first.c_str());
            if (highlightV == i)
                wattroff(win, A_REVERSE);
        }

        if (highlightV == (numOptions - 1) && highlightH == 0)
            wattron(win, A_REVERSE);
        mvwprintw(win, numOptions + 2, winW / 2 - 6, "%s", items[0].c_str());
        if (highlightV == (numOptions - 1) && highlightH == 0)
            wattroff(win, A_REVERSE);

        if (highlightV == (numOptions - 1) && highlightH == 1)
            wattron(win, A_REVERSE);
        mvwprintw(win, numOptions + 2, winW / 2 - 1, "%s", items[1].c_str());
        if (highlightV == (numOptions - 1) && highlightH == 1)
            wattroff(win, A_REVERSE);

        wrefresh(win);

        int ch = wgetch(win);
        switch (ch) {
        case KEY_UP:
            highlightV = (highlightV - 1 + numOptions) % numOptions;
            break;
        case KEY_DOWN:
            highlightV = (highlightV + 1) % numOptions;
            break;
        case KEY_LEFT:
            highlightH = (highlightH - 1 + 2) % 2;
            break;
        case KEY_RIGHT:
            highlightH = (highlightH + 1) % 2;
            break;
        case 10:
        case ' ':
            if (highlightV == (numOptions - 1) && highlightH == 1)
                running = false;
            if (highlightV == (numOptions - 1) && highlightH == 0) {
                delwin(win);
                return inputs;
            }
            break;
        case 'q':
            running = false;
            break;
        default:
            for (int i = 0; i < (numOptions - 1); i++) {

                if (inputs[i].second.second & NUMBER) {
                    ascii_filter_low = 48;
                    ascii_filter_high = 57;
                } else {
                    ascii_filter_low = 32;
                    ascii_filter_high = 127;
                }

                if (highlightV == i && ch >= ascii_filter_low && ch <= ascii_filter_high) {
                    inputs[i].second.first.push_back(ch);
                } else if (highlightV == i && (ch == KEY_BACKSPACE || ch == 127 || ch == '\b')) {
                    if (inputs[i].second.first.size() > 0) {
                        inputs[i].second.first.pop_back();
                    }
                }
            }
            break;
        }
    }

    delwin(win);

    return unchanged_result;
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
            if (highlight == SAVE_EXIT) {
                save_config(r_config);
                running = false;
            }

            if (highlight == IP_ADDRESS) {
                r_config.ipAddress = selector(" IP Address ", get_interface_info());
            }

            if (highlight == PORT) {
                r_config.port = input_box(" Input Port ", {{"Port: ", {r_config.port, NUMBER}}})[0].second.first;
                werase(stdscr);
                wrefresh(stdscr);
            }
            if (highlight == PASSIVE_PORT) {
                auto result = input_box(" Input Passive Port Range ", {{"Port Start: ", {r_config.passive_port_start, NUMBER}}, {"Port End: ", {r_config.passive_port_end, NUMBER}}});
                r_config.passive_port_start = result[0].second.first;
                r_config.passive_port_end = result[1].second.first;
                werase(stdscr);
                wrefresh(stdscr);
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
