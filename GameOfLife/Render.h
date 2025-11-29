#pragma once
#include <cstdint>
#include <GL/glut.h>

class GameState;

class Render {
public:
	Render(int height, int width, int cellPixel, int refreshMs);
	void my_init(int *argc, char **argv, GameState *game);
	void display_impl() const;
	void set_pixel(GLint x, GLint y);
	void clear_pixel(GLint x, GLint y);
	static void display();
	static void timer(int value);
private:
	std::uint32_t height;
	std::uint32_t width;
	std::uint32_t cell_pixel;
	std::uint32_t refresh_ms;
	GameState *game_ptr;
	static Render* s_instance;
};
