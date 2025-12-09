#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>

int main(int argc, char** argv) {
    constexpr std::int32_t height = 1080*32;
    constexpr std::int32_t width = 1920*32;
	constexpr std::int32_t pixel_size = 1;
	constexpr std::int32_t refresh_rate = 5;
	constexpr std::int32_t alive_prob = 30;

    Render render(&argc, argv);

    GameState game(height, width, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);

	//game.register_at_renderer();
	//render.start();
	uint32_t generation = 0;
	while (generation < 200) {
		std::cout << "Generation: " << generation << std::endl;
		game.next_generation();
		generation++;
	}
    return 0;
}