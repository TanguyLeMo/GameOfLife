#include <iostream>
#include "GameState.h"
#include <chrono>
#include <thread>
#include <GL/glut.h>
#include "Render.h"

int main(int argc, char** argv) {
    int height = 200;
    int width = 200;

    Render render(height, width, 5, 500);

    GameState game(height, width, 20, false, render);

    render.myinit(&argc, argv, &game);

    return 0;
}