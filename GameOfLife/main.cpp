#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>

int main(int argc, char** argv) {
	// Define simulation parameters
	// number of rows
    constexpr std::int32_t height = 1080;
	// number of columns
    constexpr std::int32_t width = 1920;
	// size of each cell in pixels
	constexpr std::int32_t pixel_size = 1;
	// refresh rate in milliseconds
	constexpr std::int32_t refresh_rate = 5;
	// initial probability of a cell being alive (0-100)
	constexpr std::int32_t alive_prob = 30;
	std::uint32_t multiply = 1;

    Render render(&argc, argv);
	while (multiply < 32)
	{
		GameState game(height * multiply, width * multiply, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);
		game.test_modus("testSerial");
		multiply++;
	}
	
    return 0;
}