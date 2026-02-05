#pragma once
#include <cstdint>
#include <GL/glut.h>
#include <functional>
#include <string>

class Render
{
public:
	Render(int *argc, char **argv);
	void display_impl() const;
	void set_pixel(GLint x, GLint y);
	void clear_pixel(GLint x, GLint y);
	static void display();
	static void timer(int value);

	void myregister(int height, int width, int cellPixel, int refreshMs, std::function<void(std::int32_t pos_h, std::int32_t pos_w, std::int32_t show_h, std::int32_t show_w)> draw_cb, std::function<void()> update_cb);
	void start();
	void stop();

private:
	std::int32_t pos_h;
	std::int32_t pos_w;
	std::int32_t show_h;
	std::int32_t show_w;
	static void keyboard(unsigned char key, int x, int y);
	std::uint32_t height;
	std::uint32_t width;
	std::uint32_t cell_pixel;
	std::uint32_t refresh_ms;

	std::function<void(std::int32_t pos_h, std::int32_t pos_w, std::int32_t show_h, std::int32_t show_w)> draw_callback;
	std::function<void()> update_callback;

	static Render *s_instance;
	int window_id;
};
