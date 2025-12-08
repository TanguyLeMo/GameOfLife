#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>

int main(int argc, char** argv) {
    constexpr std::int32_t height = 1080;
    constexpr std::int32_t width = 1920;
	constexpr std::int32_t pixel_size = 5;
	constexpr std::int32_t refresh_rate = 5;
	constexpr std::int32_t alive_prob = 30;

	#ifdef HAS_CUDA
		std::cout << "CUDA build enabled" << std::endl;
	#endif

    Render render(&argc, argv);

    GameState game(height, width, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);

	game.register_at_renderer();
	render.start();
    return 0;
}