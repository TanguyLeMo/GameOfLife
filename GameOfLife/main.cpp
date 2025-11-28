#include <iostream>
#include "GameState.h"
#include <chrono>
#include <thread>
#include <GL/glut.h>
#include "Render.h"

int main(int argc, char** argv) {
    int height = 1080;
    int width = 1920;
	int pixel_size = 1;
	int refresh_rate = 50;
	int alive_prob = 30;

    Render render(&argc, argv);

    GameState game(height, width, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);

	game.register_at_renderer();
	render.start();
    return 0;
}