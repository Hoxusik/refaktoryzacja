#include <curses.h>
#include <chrono>
#include <cstdlib>  
#include <ctime>    
#include "Menu.h"


int showMenu() {
    WINDOW* menuWin = newwin(6, 20, LINES / 2 - 3, COLS / 2 - 10); //wyswietlenie okienka na srodku terminala
    keypad(menuWin, TRUE);
    int highlight = 0;
    int choice = -1;
    int input;

    while (choice == -1) {
        renderMenu(menuWin, highlight);
        input = wgetch(menuWin);
        switch (input) { //wybieranie opcji
        case KEY_UP:
            highlight = (highlight + 1) % 2; 
            break;
        case KEY_DOWN:
            highlight = (highlight + 1) % 2; 
            break;
        case 10: 
            choice = highlight;
            break;
        }
    }
    delwin(menuWin);
    return choice;
}

void renderMenu(WINDOW* window, int highlight) { //wyswietlanie opcji
    const char* options[] = { "Play", "Exit" };
    int numOptions = 2;

    box(window, 0, 0);
    for (int i = 0; i < numOptions; i++) {
        if (i == highlight) {
            wattron(window, A_REVERSE);  //podswietlanie wybranej opcji
        }
        mvwprintw(window, i + 1, 2, "%s", options[i]);
        wattroff(window, A_REVERSE);
    }
    wrefresh(window);
}
