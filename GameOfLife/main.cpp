#include <iostream>
#include "GameState.h"
#include <chrono>
#include <thread>

int main() {
	int i = 0;
	GameState game = GameState(50, 50, 30, false);
	while (i < 100) {
		game.printBoard();
		game.nextGeneration();
		i++;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
	return 0;
}