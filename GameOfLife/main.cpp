#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>

int main(int argc, char** argv) {
    int height = 1080/4;
    int width = 1920/4;
	int pixel_size = 5;
	int refresh_rate = 5;
	int alive_prob = 30;

    Render render(&argc, argv);

    GameState game(height, width, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);

	game.register_at_renderer();
	render.start();
    return 0;
}