#include <iostream>
#include "GameState.h"
#include <chrono>
#include <thread>
#include <GL/glut.h>
#include "Render.h"

int main(int argc, char** argv) {
    int height = 700;
    int width = 700;

    Render render(height, width, 1, 5);

    GameState game(height, width, 10, false, render, GameState::SEED::random);

    render.my_init(&argc, argv, &game);

    return 0;
}