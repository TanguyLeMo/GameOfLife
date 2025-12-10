#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>

int main(int argc, char** argv) {
    constexpr std::int32_t height = 1080;
    constexpr std::int32_t width = 1920;
	constexpr std::int32_t pixel_size = 1;
	constexpr std::int32_t refresh_rate = 5;
	constexpr std::int32_t alive_prob = 30;

    Render render(&argc, argv);
	std::uint32_t multiply = 1;
	while (multiply < 32)
	{
		GameState game(height*multiply, width*multiply, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);
		game.test("testSerial");
		multiply++;
	}

	//game.register_at_renderer();
	//render.start();
    return 0;
}