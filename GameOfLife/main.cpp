#include <iostream>
#include "GameState.h"
#include <chrono>
#include <thread>
#include <GL/glut.h>
#include "Render.h"

int main(int argc, char** argv) {
    int height = 100;
    int width = 200;

    Render render(height, width, 5, 5);

    GameState game(height, width, 10, false, render, GameState::SEED::LargeSpaceship);

    render.myinit(&argc, argv, &game);

    return 0;
}