#define _CRT_SECURE_NO_WARNINGS
#define FROG_TEXTURE 175
#define GRASS_TEXTURE 176
#define ROCK_TEXTURE 178
#define CAR_TEXTURE 219
#define ROAD_TEXTURE 124
#define DISAPPEAR_CHANCE 10
#define DISAPPEAR_TIME 2.0
#define CHANGE_SPEED_CHANCE 20
#define MID_X LINES / 2 - 3
#define MID_Y COLS / 2 - 10
#define STATUS_HEIGHT 5
#define STATUS_WIDTH 15
#define STATUS_X 50
#define TIMERS_HEIGHT 4
#define TIMERS_WIDTH 25
#define END_HEIGHT 6
#define END_WIDTH 20
#define CARS_UPDATE_TIME 0.2

#include <curses.h>
#include <chrono>
#include <cstdlib>  
#include <ctime>    
#include <cstdio>
#include "Menu.h"
using namespace std;
using namespace chrono;

struct Config {
    int mapWidth;
    int mapHeight;
    int numberOfCars;
    int rockCount; 
};

struct car {
    int x;
    int y;
    int speed;
    int direction;
    int waitTime;
    int type; 
    time_point<system_clock> disappearTime;  
    bool isActive;  
};

struct rock {
    int x;
    int y;
};


void initTimersWindow(WINDOW*& win) { //stworzenie okinka dla timerow
    win = newwin(3, 25, 0, 0); 
    box(win, 1, 1); 
    wrefresh(win);
}

void displayTimers(WINDOW* win, int points, int moveTime) { //wyswietlenie timerow
    werase(win); 
    box(win, 0, 0); 

    mvwprintw(win, 1, 1, "Bonusowe punkty: %d",points);
    mvwprintw(win, 2, 1, "Czas na ruch: %d", moveTime);

    wrefresh(win); 
}

void displayStatus(WINDOW* win) { //dane w okienku status
    werase(win);
    box(win, 0, 0);
    mvwprintw(win, 1, 1, "Piotr");
    mvwprintw(win, 2, 1, "Staszko");
    mvwprintw(win, 3, 1, "197938");

    wrefresh(win);
}


void generateRocks(rock* rocks, int rockCount, int* roads, int numRoads, int mapWidth, int mapHeight) {
    for (int i = 0; i < rockCount; i++) {
        bool validPosition = false;
        while (!validPosition) {
            int x = rand() % mapWidth + 1;  
            int y = rand() % mapHeight + 1; 

            validPosition = true;

            for (int j = 0; j < numRoads; j++) { //sprawdza czy na wylosowanym x istnieje droga, jesli tak to kamien nie moze byc postawiony
                if (x == roads[j]) {
                    validPosition = false;
                    break;
                }
            }

            if (validPosition) {
                rocks[i].x = x;
                rocks[i].y = y;
            }
        }
    }
}

void generateRoadPositions(int* roads, int numRoads, int mapWidth) {
    int count = 0;
    while (count < numRoads) {
        int roadX = rand() % (mapWidth - 2) + 2; 
        bool exists = false;

        
        for (int i = 0; i < count; i++) { //sprawdza czy na wylosowanym x istnieje juz inna droga
            if (roads[i] == roadX) {
                exists = true;
                break;
            }
        }

        if (!exists) {
            roads[count] = roadX;
            count++;
        }
    }
}


void generateCars(car* cars, int* roads, int numRoads, int mapHeight, const Config& config) {
    int friendlyCount = 0;
    int normalCount = 0;
    int stoppingCount = 0;

    for (int i = 0; i < numRoads; i++) {
        cars[i].x = roads[i];                 
        cars[i].y = rand() % (mapHeight - 2) + 1;        
        cars[i].speed = 1 + rand() % 2;        
        cars[i].waitTime = 0;

        if (cars[i].y <= mapHeight / 2) { //jesli samochod pojawil sie w gornej czesci mapy jedzie w dol, inaczej w gore
            cars[i].direction = 1;  //w dol
        }
        else {
            cars[i].direction = -1; //w gore
        }

        int TypeChance = rand() % 100;

        if (TypeChance < 30) { //szansa na samochod, ktory sie zatrzymuje
            cars[i].type = 3; 
        }
        else if (TypeChance < 50) { //szansa na przyjazny samochod
            cars[i].type = 2; 
        }
        else {
            cars[i].type = 1;  //szansa na zwykly samochod
        }
    }
}

bool readConfig(const char* filename, Config& config) { //wczytanie configu z pliku
    FILE* file = fopen(filename, "r");
    if (!file) return false;

    fscanf(file, "mapWidth=%d\n", &config.mapWidth);
    fscanf(file, "mapHeight=%d\n", &config.mapHeight);
    fscanf(file, "NumberOfCars=%d\n", &config.numberOfCars);
    fscanf(file, "RockCount=%d\n", &config.rockCount); 

    fclose(file);
    return true;
}

void renderCars(WINDOW* container, car cars[], int carCount) {
    wattron(container, COLOR_PAIR(1));
    for (int i = 0; i < carCount; i++) {
        if (cars[i].isActive) {  
            
            switch (cars[i].type) { //kolorowanie samohochod wzgledem ich typu
            case 1:  
                wattron(container, COLOR_PAIR(1));
                break;
            case 2:  
                wattron(container, COLOR_PAIR(5));
                break;
            case 3:  
            default:
                wattron(container, COLOR_PAIR(2));
                break;
            }

            wmove(container, cars[i].y, cars[i].x); //wyswietlanie gornej czesci samochodu
            waddch(container, CAR_TEXTURE);  
            wmove(container, cars[i].y + 1, cars[i].x); //wyswietlanie dolnej czesci samochodu
            waddch(container, CAR_TEXTURE);  

            wattroff(container, COLOR_PAIR(5));  
            wattroff(container, COLOR_PAIR(2));
            wattroff(container, COLOR_PAIR(1));
        }
    }
}

void renderRocks(WINDOW* container, rock* rocks, int rockCount) { //wyswietlanie kamieni na mapie
    wattron(container, COLOR_PAIR(3));  
    for (int i = 0; i < rockCount; i++) {
        wmove(container, rocks[i].y, rocks[i].x);
        waddch(container, ROCK_TEXTURE);  
    }
}

void render(WINDOW* container, int* roads, int numRoads, car* cars, rock rocks[], int rockCount, const Config& config) { 
    wbkgd(container, COLOR_PAIR(1));
    box(container, 0, 0);

    wattron(container, COLOR_PAIR(2));

    
    for (int i = 0; i < config.mapHeight; i++) { //wyswietlanie trawy na calej mapie
        wmove(container, i + 1, 1);
        for (int j = 0; j < config.mapWidth; j++) {
        waddch(container, GRASS_TEXTURE);  
        }
    }

    wattron(container, COLOR_PAIR(1));

    
    for (int i = 0; i < numRoads; i++) { //wyswietlanie drog na mapie
        int roadX = roads[i]; 
        for (int y = 0; y < config.mapHeight; y++) {
            wmove(container, y + 1, roadX); 
            waddch(container, ROAD_TEXTURE); 
        }
    }
    wattroff(container, COLOR_PAIR(1)); 
   
    renderCars(container, cars, numRoads);

    renderRocks(container, rocks, rockCount);

}

bool isRockCollision(int x, int y, rock rocks[], int rockCount) {
    for (int i = 0; i < rockCount; i++) {
        if (rocks[i].x == x && rocks[i].y == y) {
            return true; 
        }
    }
    return false;
}

bool ifCarCollision(int x, int y, car cars[], int carCount) {
    for (int i = 0; i < carCount; i++) {
        if (cars[i].isActive) {
            if ((cars[i].x == x && cars[i].y == y) || (cars[i].x == x && cars[i].y + 1 == y)) {
                return true;
            }
        }
    }
    return false;
}

void WinMessage(WINDOW* menuWin) { //wiadomosc, gdy wygrana

    clear();
    box(menuWin, 0, 0);
    mvwprintw(menuWin, 2, 4, "Wygrales!");
    wrefresh(menuWin);
    wgetch(menuWin);
}

void LoseMessage(WINDOW* menuWin) { //wiadomosc, gdy przegrana

    clear();
    box(menuWin, 0, 0);
    mvwprintw(menuWin, 2, 4, "Przegrales!");
    wrefresh(menuWin);
    wgetch(menuWin);
}

WINDOW* createGWin(const Config& config) { //stworzenie okienka gry
    return newwin(config.mapHeight + 2, config.mapWidth + 2,
        (LINES - config.mapHeight) / 2,
        (COLS - config.mapWidth) / 2);
}

int my_abs(int a) { //wartosc bezwzgledna
    if (a > 0)
        return a;
    else
        return -a;
}

void updateActiveCars(car* cars, int numRoads, int posx, int posy, const Config& config, time_point<system_clock>& start) { //logika aktywnych samochodow
    time_point<system_clock> now = system_clock::now();
    duration<double> elapsed_seconds = now - start;

    if (elapsed_seconds.count() >= CARS_UPDATE_TIME) { 
        start = now;
        for (int i = 0; i < config.numberOfCars; i++) {
            if (cars[i].isActive) {
                cars[i].waitTime++;

                if (cars[i].waitTime >= cars[i].speed) {
                    cars[i].waitTime = 0;
                    
                    if (cars[i].type == 3) {
                        int distance = my_abs(cars[i].x - posx) + my_abs(cars[i].y - posy); //obliczanie dystansu miedzy samochodem a graczem
                        if (distance <= 3) {
                            continue;  
                        }
                    }

                    
                    if (cars[i].y <= 1 || cars[i].y >= config.mapHeight - 1) { //jesli samochod na granicy mapy
                        if (rand() % 100 < DISAPPEAR_CHANCE) {
                            cars[i].isActive = false;
                            cars[i].disappearTime = now;
                        }
                        else {
                            if (cars[i].y <= 1) {
                                cars[i].direction = 1; //ruch w gore
                            }
                            else if (cars[i].y >= config.mapHeight - 1) {
                                cars[i].direction = -1; //ruch w dol
                            }

                            if (rand() % 100 < CHANGE_SPEED_CHANCE) { //losowanie, czy samochod zmieni predkosc
                                cars[i].speed = 1 + rand() % 2;
                            }
                        }
                    }
                    cars[i].y += cars[i].direction; //przemieszczenie samochodu zgodnie z kierunkiem
                }
            }
        }
    }
}

void updateInactiveCars(car* cars, int numRoads, const Config& config, time_point<system_clock>& start) {
    time_point<system_clock> now = system_clock::now();

    for (int i = 0; i < config.numberOfCars; i++) {
        if (!cars[i].isActive) {
            duration<double> disappearanceElapsed = now - cars[i].disappearTime;
            if (disappearanceElapsed.count() >= DISAPPEAR_TIME) {  
                cars[i].y = (rand() % (config.mapHeight - 2)) + 1;  
                cars[i].isActive = true; 
                cars[i].waitTime = 0;

               
                int carTypeChance = rand() % 100;
                if (carTypeChance < 30) {
                    cars[i].type = 3; //zatrzymujacy sie 
                }
                else if (carTypeChance < 50) {
                    cars[i].type = 2; //przyjazny
                }
                else {
                    cars[i].type = 1; //zwykly
                }

                
                if (cars[i].y <= config.mapHeight / 2) {
                    cars[i].direction = 1; //w dol
                }
                else {
                    cars[i].direction = -1; //w gore
                }
            }
        }
    }
}


void updateCarsMovement(car* cars, int numRoads, time_point<system_clock>& start, const Config& config, bool& endGame, int posx, int posy) {
    using namespace chrono;
    if (ifCarCollision(posx, posy, cars, config.numberOfCars)) endGame = true;
    updateActiveCars(cars, numRoads, posx, posy, config, start);

    updateInactiveCars(cars, numRoads, config, start);
}


void updateTime(int& Points, int& moveTime, time_point<system_clock>& lastTime, bool& endGame) {
    using namespace chrono;
    time_point<system_clock> now = system_clock::now();
    duration<double> bonusElapsed = now - lastTime; //obliczanie czasu, ktory minal od ostatniej zmiany timerow
    if (bonusElapsed.count() >= 1.0) { //jesli wiekszy niz 1 sekunda to zmniejsz wartosci o 1
        if (Points > 0) Points--;
        if (moveTime > 0) moveTime--;
        else endGame = true;
        lastTime = now;  
    }
}


void drawPlayer(WINDOW* map, int posx, int posy) {
    wattron(map, COLOR_PAIR(2));
    wmove(map, posy, posx);
    waddch(map, FROG_TEXTURE);
    wattroff(map, COLOR_PAIR(2));
    wrefresh(map);
}

WINDOW* initcurses() {
    WINDOW* terminal = initscr();
    keypad(terminal, TRUE);
    cbreak();
    noecho();
    nodelay(terminal, TRUE);
    start_color();
    curs_set(0);
    PDC_set_title("Jumping Frog");
    refresh();

    init_pair(1, COLOR_WHITE, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_BLACK, COLOR_WHITE);
    init_pair(4, COLOR_BLUE, COLOR_GREEN);
    init_pair(5, COLOR_YELLOW, COLOR_BLACK);


    return terminal;
}

void CheckWin(int posx, int mapWidth, bool& GameWon) {
    if (posx == mapWidth) {
        GameWon = true; 
    }
}

bool isOnMap(int x, int y, int mapWidth, int mapHeight) {
    if (x >= 1 && x <= mapWidth && y >= 1 && y <= mapHeight)
        return true;
    return false;
}

void PlayerMove(int& posx, int& posy, int& moveTime, system_clock::time_point& inT, system_clock::time_point& inTE, rock* rocks, car* cars, bool& endGame, bool& GameWon, Config& config) {
    
    int in = getch();
    inTE = system_clock::now();
    duration<double> waitT = inTE - inT;

    
    if (in != -1 && waitT.count() > 0.2) { //delay 0.2 sekundy miedzy ruchami gracza
        inT = system_clock::now();  


        int newX = posx;
        int newY = posy;

        if (in == 'd') {
            newX++;
        }
        else if (in == 'a') {
            newX--;
        }
        else if (in == 'w') {
            newY--;
        }
        else if (in == 's') {
            newY++;
        }

        
        if ((in == 'd' || in == 'a' || in == 'w' || in == 's') && isOnMap(newX, newY, config.mapWidth, config.mapHeight) && !isRockCollision(newX, newY, rocks, config.rockCount)) {
            posx = newX;
            posy = newY;
            moveTime = 3;
        }

       
        if (ifCarCollision(posx, posy, cars, config.numberOfCars)) {
            endGame = true;
        }

        CheckWin(posx, config.mapWidth, GameWon);
    }
}

void cleanAll(int* roads, car* cars, rock* rocks) {
    free(roads);
    free(cars);
    free(rocks);
}

void initMemory(Config& config, int& numRoads, int& bonusPoints, int& moveTime, int*& roads, car*& cars, rock*& rocks) { //dynamiczne alokowanie pamieci
    numRoads = config.numberOfCars;
    roads = (int*)malloc(numRoads * sizeof(int));
    generateRoadPositions(roads, numRoads, config.mapWidth);

    cars = (car*)malloc(numRoads * sizeof(car));
    generateCars(cars, roads, numRoads, config.mapHeight, config);

    rocks = (rock*)malloc(config.rockCount * sizeof(rock));
    generateRocks(rocks, config.rockCount, roads, numRoads, config.mapWidth, config.mapHeight);
}

WINDOW* createTWin(int height, int width, int startY, int startX) { //stworzenie okienka z boxem dookola

    WINDOW* newWindow = newwin(height, width, startY, startX);
    box(newWindow, 0, 0);
    wrefresh(newWindow);
    return newWindow;
}

void end(bool GameWon, WINDOW* Win, int* roads, car* cars, rock* rocks) { //wyswietlanie wiadomosci zogdnie z rezultatme gry
    clear();
    refresh();
    if (GameWon) {
        WinMessage(Win);
    }
    else
        LoseMessage(Win);

    cleanAll(roads, cars, rocks);
    endwin();
}

void gameLoop(Config& config, int& posx, int& posy, int* roads, int& moveTime, int& bonusPoints, car* cars, rock* rocks, WINDOW* map, WINDOW* timers_window, WINDOW* status, bool& endGame, bool& GameWon, time_point<system_clock>& start, time_point<system_clock>& lastTime, time_point<system_clock>& inTE, time_point<system_clock>&inT) {

    while (!endGame && !GameWon) {
        displayTimers(timers_window, bonusPoints, moveTime); 
        render(map, roads, config.numberOfCars, cars, rocks, config.rockCount, config); 
        displayStatus(status);

        updateTime(bonusPoints, moveTime, lastTime, endGame);

        updateCarsMovement(cars, config.numberOfCars, start, config, endGame, posx, posy);
        PlayerMove(posx, posy, moveTime, inT, inTE, rocks, cars, endGame, GameWon, config);
        drawPlayer(map, posx, posy);
    }
}

int main() {
    srand(time(0));  

    Config config; 

    if (!readConfig("config.txt", config)) {
        printf("Blad\n");
        return 1; 
    }

    int numRoads = config.numberOfCars;

    int points = 100;
    int moveTime = 3;

    int posx = 1;
    int posy = config.mapHeight / 2;

    bool endGame = false;
    bool GameWon = false;

    int* roads = 0;
    car* cars = 0;
    rock* rocks = 0;

    initMemory(config, numRoads, points, moveTime, roads, cars, rocks);
    initcurses();

    if (showMenu() == 1) {
        endwin();
        return 0;
    }
    clear();

    //tworzenie okienek
    WINDOW* map = createGWin(config);

    WINDOW* timers = createTWin(TIMERS_HEIGHT, TIMERS_WIDTH, 0, 0);

    WINDOW* status = createTWin(STATUS_HEIGHT, STATUS_WIDTH, 0, STATUS_X);

    WINDOW* Win = newwin(END_HEIGHT, END_WIDTH, MID_X, MID_Y);

    //tworzenie zmiennych czasowych
    time_point<system_clock> start, lastTime, inTE, inT;
    start = system_clock::now();
    lastTime = start;

    //glowna petla gry
    gameLoop(config, posx, posy, roads, moveTime, points, cars, rocks, map, timers, status, endGame, GameWon, start, lastTime, inTE, inT);
     
    //wyswietlenie komunikatu, wyczyszczenie pamieci
    end(GameWon, Win, roads, cars, rocks);
}
