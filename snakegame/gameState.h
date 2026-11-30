#ifndef GAMESTATE_H
#define GAMESTATE_H

#include <string>
#include "grid.h"
#include "snake.h"
#include "food.h"

using namespace std;

class Game {
private:
    Grid board;
    Snake snake;
    Food food;
    int foodEaten;
    int steps;
    string status;
    
    int mode;
    double lastAutoMove;
    int bfsCalls;

    int simSteps[400];
    int simFood[400];
    string simStatus[400];
    int simBfsCalls[400];
    double simTime[400];


    bool isSafeCell(int row, int col);
    void manualDirection(int& rowChange, int& colChange);
    bool randomDirection(int& rowChange, int& colChange);
    bool greedyDirection(int& rowChange, int& colChange);
    bool bfsDirection(int& rowChange, int& colChange);
    bool hybridDirection(int& rowChange, int& colChange);
    void runSimulation();
    void saveResults();
    int moveSnake(int rowChange, int colChange);

public:
    Game();

    int getWidth() const;
    int getHeight() const;
    int getFoodEaten() const;
    int getSteps() const;
    string getStatus() const;

    int handleInput();
    void eatFood();
    void update();
    void reset();
    void depict();
};

#endif
