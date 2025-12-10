#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>
#include <mpi.h>

int main(int argc, char** argv) {
	MPI_Init(&argc, &argv);
    constexpr std::int32_t height = 1080;
    constexpr std::int32_t width = 1920;
	constexpr std::int32_t pixel_size = 1;
	constexpr std::int32_t refresh_rate = 5;
	constexpr std::int32_t alive_prob = 30;
	std::uint32_t multiply = 2;

    Render render(&argc, argv);
	GameState game(height*multiply, width*multiply, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);
	game.register_at_renderer();
	render.start();
	
	MPI_Finalize();
    return 0;
}