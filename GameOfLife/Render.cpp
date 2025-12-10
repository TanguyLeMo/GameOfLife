#include "Render.h"

#include <GL/glut.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>

Render* Render::s_instance = nullptr;

Render::Render(int* argc, char** argv)
	: height(0), width(0), cell_pixel(0), refresh_ms(0), draw_callback(nullptr), update_callback(nullptr), window_id(0)
{
    s_instance = this;
    glutInit(argc, argv);
}

void Render::myregister(int height, int width, int cell_pixel, int refresh_ms, std::function<void()> draw_cb, std::function<void()> update_cb)
{
	this->height = height;
	this->width = width;
	this->cell_pixel = cell_pixel;
	this->refresh_ms = refresh_ms;
    const std::uint32_t winW = std::max(100u, width * this->cell_pixel);
    const std::uint32_t winH = std::max(100u, height * this->cell_pixel);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(10, 10);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    this ->window_id = glutCreateWindow("Game of Life");
    glClearColor(1.0f, 1.0f, 1.0f, 0.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)width, 0.0, (GLdouble)height);
    glutDisplayFunc(Render::display);
    draw_callback = std::move(draw_cb);
    update_callback = std::move(update_cb);
    glutTimerFunc(refresh_ms, Render::timer, 0);
}

void Render::start()
{
    glutMainLoop();
}

void Render::stop() {}

void Render::set_pixel(const GLint x,const GLint y)
{
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2i(x,   y);
    glVertex2i(x+1, y);
    glVertex2i(x+1, y+1);
    glVertex2i(x,   y+1);
    glEnd();
}

void Render::clear_pixel(const GLint x,const GLint y)
{
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2i(x,   y);
    glVertex2i(x+1, y);
    glVertex2i(x+1, y+1);
    glVertex2i(x,   y+1);
    glEnd();
}

void Render::display_impl() const
{
    if (draw_callback) {
        draw_callback();
    }
    glFlush();
}

void Render::display()
{
    if (!s_instance) return;
    const auto begin = std::chrono::system_clock::now();
    s_instance->display_impl();
	const auto end = std::chrono::system_clock::now();
	std::cout << "Render time: " << (end - begin) << " seconds." << std::endl;
}

void Render::timer(const int value)
{
    (void)value;
    if (!s_instance) return;
    if (s_instance->update_callback) {
        s_instance->update_callback();
    }
    glutPostRedisplay();
    glutTimerFunc(s_instance->refresh_ms, Render::timer, 0);
}

void Render::PPMWriter(const unsigned char* in, const std::string& name, int height, int width)
{
    std::ofstream file(name, std::ios::out | std::ios::binary);
    if (!file) return;
    file << "P6\n" << width << " " << height << "\n255\n";

    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    const std::size_t pixels = w * h;

    unsigned char color[3];
    for (std::size_t i = 0; i < pixels; ++i) {
        const unsigned char r = in[i * 3 + 0];
        const unsigned char g = in[i * 3 + 1];
        const unsigned char b = in[i * 3 + 2];
        const float lum = 0.299f * r + 0.587f * g + 0.114f * b;
        const unsigned char v = (lum > 127.5f) ? 255u : 0u; // white or black
        color[0] = v;
        color[1] = v;
        color[2] = v;
        file.write(reinterpret_cast<const char*>(color), 3);
    }

    file.close();
}

void Render::save_frame(const std::string filename, int32_t height, int32_t width)
{
    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    std::vector<unsigned char> image(w * h * 3);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, image.data());

    PPMWriter(image.data(), filename, height, width);
}