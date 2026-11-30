#include <iostream>
#include <string>
#include <cstdlib>
#include "gridStuff.h"
#include "food.h"
#include "grid.h"
#include "snake.h"
#include "raylib.h"
#include "gameState.h"
#include <queue>
#include <utility>
#include <cstdlib>
#include <ctime>
#include <fstream>
using namespace std;

Game::Game() {
    foodEaten = 0;
    steps = 0;
    bfsCalls = 0;
    status = "RUNNING";
    mode = 0;
    lastAutoMove = 0;
}


int Game::getWidth() const {
    return board.getWidth() + 200;
}


int Game::getHeight() const {
    return board.getHeight();
}


int Game::getFoodEaten() const {
    return foodEaten;
}


int Game::getSteps() const {
    return steps;
}


string Game::getStatus() const {
    return status;
}


void Game::reset() {
    snake = Snake();
    food = Food();
    foodEaten = 0;
    steps = 0;
    bfsCalls = 0;
    status = "RUNNING";
    lastAutoMove = GetTime();
}


bool Game::isSafeCell(int row, int col) {
    if (!board.isInside(row, col)) {
        return false;
    }

    bool eatNext = (row == food.getRow() && col == food.getCol());

    for (int i = 0; i < snake.getBodyLength(); i++) {
        if (row == snake.getBodyRow()[i] && col == snake.getBodyCol()[i]) {
            if (i == snake.getBodyLength() - 1 && !eatNext) {
                return true;
            }

            return false;
        }
    }


    return true;
}


void Game::manualDirection(int& rowChange, int& colChange) {
    if (IsKeyPressed(KEY_UP)) {
        rowChange = -1;
    } else if (IsKeyPressed(KEY_DOWN)) {
        rowChange = 1;
    } else if (IsKeyPressed(KEY_LEFT)) {
        colChange = -1;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        colChange = 1;
    }
}



bool Game::randomDirection(int& rowChange, int& colChange) {
    int rowDirections[4] = {-1, 1, 0, 0};
    int colDirections[4] = {0, 0, -1, 1};
    int validDirections[4];
    int validCount = 0;

    for (int i = 0; i < 4; i++) {
        int newRow = snake.getRow() + rowDirections[i];
        int newCol = snake.getCol() + colDirections[i];

        if (isSafeCell(newRow, newCol)) {
            validDirections[validCount] = i;
            validCount++;
        }
    }

    if (validCount == 0) {
        return false;
    }

    int chosen = validDirections[rand() % validCount];
    rowChange = rowDirections[chosen];
    colChange = colDirections[chosen];

    return true;
}


bool Game::greedyDirection(int& rowChange, int& colChange) {
    int rowDirections[4] = {-1, 1, 0, 0};
    int colDirections[4] = {0, 0, -1, 1};
    int bestDistance = 1000000;
    bool found = false;

    for (int i = 0; i < 4; i++) {
        int newRow = snake.getRow() + rowDirections[i];
        int newCol = snake.getCol() + colDirections[i];

        if (!isSafeCell(newRow, newCol)) {
            continue;
        }

        int distance = abs(food.getRow() - newRow) + abs(food.getCol() - newCol);

        if (distance < bestDistance) {
            bestDistance = distance;
            rowChange = rowDirections[i];
            colChange = colDirections[i];
            found = true;
        }
    }
    return found;
}


bool Game::bfsDirection(int& rowChange, int& colChange) {
    bfsCalls++;
    queue<pair<int, int>> q;

    bool visited[20][20] = {false};
    int parentRow[20][20];
    int parentCol[20][20];

    int startRow = snake.getRow();
    int startCol = snake.getCol();
    int foodRow = food.getRow();
    int foodCol = food.getCol();

    int rowDirections[4] = {-1, 1, 0, 0};
    int colDirections[4] = {0, 0, -1, 1};

    q.push({startRow, startCol});
    visited[startRow][startCol] = true;

    bool found = false;

    int bestRow = startRow;
    int bestCol = startCol;
    int bestDistance = abs(startRow - foodRow) + abs(startCol - foodCol);

    while (!q.empty()) {
        pair<int, int> current = q.front();
        q.pop();

        int row = current.first;
        int col = current.second;
        
        int distance = abs(row - foodRow) + abs(col - foodCol);

        if ((row != startRow || col != startCol) && ((bestRow == startRow && bestCol == startCol) || distance < bestDistance)) {
            bestDistance = distance;
            bestRow = row;
            bestCol = col;
        }

        if (row == foodRow && col == foodCol) {
            found = true;
            break;
        }

        for (int i = 0; i < 4; i++) {
            int newRow = row + rowDirections[i];
            int newCol = col + colDirections[i];

            if (!isSafeCell(newRow, newCol)) {
                continue;
            }

            if (visited[newRow][newCol]) {
                continue;
            }

            visited[newRow][newCol] = true;
            parentRow[newRow][newCol] = row;
            parentCol[newRow][newCol] = col;

            q.push({newRow, newCol});
        }
    }

    int nextRow;
    int nextCol;

    if (found) {
        nextRow = foodRow;
        nextCol = foodCol;
    } 
    else {
        nextRow = bestRow;
        nextCol = bestCol;
    }

    if (nextRow == startRow && nextCol == startCol) {
        return false;
    }

    while (parentRow[nextRow][nextCol] != startRow ||
           parentCol[nextRow][nextCol] != startCol) {

        int prevRow = parentRow[nextRow][nextCol];
        int prevCol = parentCol[nextRow][nextCol];

        nextRow = prevRow;
        nextCol = prevCol;
    }

    rowChange = nextRow - startRow;
    colChange = nextCol - startCol;

    return true;
}


bool Game::hybridDirection(int& rowChange, int& colChange) {
    if (snake.getBodyLength() + 1 > 38) {
        return bfsDirection(rowChange, colChange);
    }

    bool found = greedyDirection(rowChange, colChange);

    if (!found) {
        return false;
    }

    int currentDistance = abs(food.getRow() - snake.getRow()) + abs(food.getCol() - snake.getCol());

    int newRow = snake.getRow() + rowChange;
    int newCol = snake.getCol() + colChange;

    int nextDistance = abs(food.getRow() - newRow) + abs(food.getCol() - newCol);

    if (nextDistance < currentDistance) {
        return true;
    }
    else {
        return bfsDirection(rowChange, colChange);
    }
}



void Game::runSimulation() {
    int oldMode = mode;

    for (int algorithm = 1; algorithm <= 4; algorithm++) {
        mode = algorithm;
        clock_t start = clock();
        int totalBfsCalls = 0;

        for (int i = 0; i < 100; i++) {
            reset();

            clock_t gameStart = clock();

            while (status == "RUNNING") {
                int rowChange = 0;
                int colChange = 0;
                bool found = false;

                if (mode == 1) {
                    found = randomDirection(rowChange, colChange);
                }
                else if (mode == 2) {
                    found = greedyDirection(rowChange, colChange);
                }
                else if (mode == 3) {
                    found = bfsDirection(rowChange, colChange);
                }
                else if (mode == 4) {
                    found = hybridDirection(rowChange, colChange);
                }

                if (!found) {
                    status = "DEAD";
                    break;
                }

                moveSnake(rowChange, colChange);
                update();
            }

            clock_t gameEnd = clock();
            double gameTime = double(gameEnd - gameStart) / CLOCKS_PER_SEC * 1000;

            cout << "Algorithm: " << mode
                 << " | Run: " << i + 1
                 << " | Steps: " << steps
                 << " | Food: " << foodEaten
                 << " | Status: " << status
                 << " | BFS Calls: " << bfsCalls
                 << " | Time: " << gameTime << " ms" << endl;

            int index = (algorithm - 1) * 100 + i;

            simSteps[index] = steps;
            simFood[index] = foodEaten;
            simStatus[index] = status;
            simBfsCalls[index] = bfsCalls;
            simTime[index] = gameTime;

            totalBfsCalls += bfsCalls;
        }

        clock_t end = clock();

        string algName;

        if (mode == 1) {
            algName = "randomDirection";
        }
        else if (mode == 2) {
            algName = "greedyDirection";
        }
        else if (mode == 3) {
            algName = "bfsDirection";
        }
        else if (mode == 4) {
            algName = "hybridDirection";
        }

        cout << endl;
        cout << endl;
        cout << "ALGO: " << algName << " is done!" << endl;

        double timeTaken = double(end - start) / CLOCKS_PER_SEC;

        cout << algName << " execution time: "
             << timeTaken * 1000 << " milliseconds" << endl;

        cout << "Total BFS Calls: "
             << totalBfsCalls << endl;

        cout << "Average BFS Calls: "
             << double(totalBfsCalls) / 100 << endl;
    }

    cout << endl;
    cout << "simulation is done!" << endl;

    saveResults();

    mode = oldMode;
    reset();
}



void Game::saveResults() {
    ifstream infile("results.csv");
    string header;
    bool hasHeader = false;

    if (getline(infile, header)) {
        hasHeader = true;
    }

    infile.close();

    ofstream outfile("results.csv", ios::app);

    if (!outfile.is_open()) {
        cout << "Failed to open results.csv" << endl;
        return;
    }

    if (!hasHeader) {
        outfile << "Algorithm,Run,Steps,Food,Status,BFSCalls,TimeMs" << endl;
    }

    for (int i = 0; i < 400; i++) {
        string algName;

        if (i < 100) {
            algName = "Random";
        }
        else if (i < 200) {
            algName = "Greedy";
        }
        else if (i < 300) {
            algName = "BFS";
        }
        else {
            algName = "Hybrid";
        }

        outfile << algName << ","
                << i % 100 + 1 << ","
                << simSteps[i] << ","
                << simFood[i] << ","
                << simStatus[i] << ","
                << simBfsCalls[i] << ","
                << simTime[i] << endl;
    }

    outfile.close();

    if (!outfile) {
        cout << "Failed to save results." << endl;
        return;
    }

    cout << "Results saved to results.csv!" << endl;
}


int Game::moveSnake(int rowChange, int colChange) {
    if (rowChange == 0 && colChange == 0) {
        return 0;
    }

    int result = snake.move(rowChange, colChange, board);

    if (result == 1) {
        steps++;
    } else if (result == -1) {
        status = "DEAD";
    }

    return result;
}


int Game::handleInput() {
    if (IsKeyPressed(KEY_ONE)) {
        mode = 0;
        reset();
        return 0;
    } 
    else if (IsKeyPressed(KEY_TWO)) {
        mode = 1;
        reset();
        return 0;
    } 
    else if (IsKeyPressed(KEY_THREE)) {
        mode = 2;
        reset();
        return 0;
    } 
    else if (IsKeyPressed(KEY_FOUR)) {
        mode = 3;
        reset();
        return 0;
    }
    else if (IsKeyPressed(KEY_R)) {
        reset();
        return 0;
    }    
    else if (IsKeyPressed(KEY_FIVE)) {
        mode = 4;
        reset();
        return 0;
}
    else if (IsKeyPressed(KEY_SIX)) {
        runSimulation();
        return 0;
}
    if (status != "RUNNING") {
        return -1;
    }

    int rowChange = 0;
    int colChange = 0;
    bool found = true;

    if (mode == 0) {
        manualDirection(rowChange, colChange);
    } else {
        if (GetTime() - lastAutoMove < 0.015) {
            return 0;
        }
        lastAutoMove = GetTime();

        if (mode == 1) {
            found = randomDirection(rowChange, colChange);
        } 
        else if (mode == 2) {
            found = greedyDirection(rowChange, colChange);
        }
        else if (mode == 3) {
            found = bfsDirection(rowChange, colChange);
        }
        else if (mode == 4) {
            found = hybridDirection(rowChange, colChange);
        }
    }

    if (!found) {
        status = "DEAD";
        return -1;
    }

    return moveSnake(rowChange, colChange);
}

void Game::eatFood() {
    food.eliminate();
    foodEaten++;
    snake.eat();
}


void Game::update() {
    if (status != "RUNNING") {
        return;
    }

    if (snake.getIsAlive() && !food.getIsEaten() &&
        snake.getRow() == food.getRow() && snake.getCol() == food.getCol()) {
        eatFood();

        if (foodEaten >= 100) {
            status = "WON";
        } else {
            food.spawn(snake.getRow(), snake.getCol(),
                       snake.getBodyRow(), snake.getBodyCol(),
                       snake.getBodyLength(), board);
        }
    }

    if (steps >= 5000 && status == "RUNNING") {
        status = "TIMEOUT";
    }
}


void Game::depict() {
    BeginDrawing();
    ClearBackground(RAYWHITE);

    board.draw();
    snake.drawHead();
    snake.drawBody();

    if (!food.getIsEaten()) {
        food.draw();
    }

    int x = board.getWidth();
    DrawRectangle(x, 0, 200, board.getHeight(), LIGHTGRAY);
    DrawText("SNAKELAB", x + 15, 25, 25, BLACK);

    if (mode == 0) {
        DrawText("Mode: MANUAL", x + 15, 60, 18, BLACK);
    } else if (mode == 1) {
        DrawText("Mode: RANDOM", x + 15, 60, 18, BLACK);
    } else if (mode == 2) {
        DrawText("Mode: GREEDY", x + 15, 60, 18, BLACK);
    } else if (mode == 3) {
        DrawText("Mode: BFS", x + 15, 60, 18, BLACK);
    }
    else if (mode == 4) {
        DrawText("Mode: HYBRID", x + 15, 60, 18, BLACK);
    }

    DrawText(("Steps: " + to_string(steps)).c_str(), x + 15, 105, 20, BLACK);
    DrawText(("Food: " + to_string(foodEaten)).c_str(), x + 15, 145, 20, BLACK);
    DrawText(("Length: " + to_string(snake.getBodyLength() + 1)).c_str(), x + 15, 185, 20, BLACK);
    DrawText(("BFS Calls: " + to_string(bfsCalls)).c_str(), x + 15, 215, 18, BLACK);
    DrawText("Status:", x + 15, 245, 20, BLACK);
    DrawText(status.c_str(), x + 15, 275, 20, DARKGRAY);

    DrawText("Goal: 100 food", x + 15, 320, 17, BLACK);
    DrawText("Max: 5000 steps", x + 15, 350, 17, BLACK);

    DrawText("1: Manual", x + 15, 390, 17, BROWN);
    DrawText("2: Random", x + 15, 420, 17, BROWN);
    DrawText("3: Greedy", x + 15, 450, 17, BROWN);
    DrawText("4: BFS", x + 15, 480, 17, BROWN);
    DrawText("5: Hybrid", x + 15, 510, 17, BROWN);
    DrawText("6: Run SIM", x + 15, 540, 17, ORANGE);
    DrawText("R: Restart", x + 15, 570, 17, BLACK);


    if (status != "RUNNING") {
        DrawRectangle(105, 220, 390, 165, RAYWHITE);

        if (status == "WON") {
            DrawText("YOU WIN!", 175, 250, 40, DARKGREEN);
        } else if (status == "DEAD") {
            DrawText("GAME OVER", 165, 250, 40, BLACK);
        } else if (status == "TIMEOUT") {
            DrawText("TIME LIMIT", 165, 250, 40, BLACK);
        }

        DrawText(("Food eaten: " + to_string(foodEaten)).c_str(), 180, 310, 24, BLACK);
        DrawText("Press R to restart", 180, 350, 20, DARKGRAY);
    }

    EndDrawing();
}
