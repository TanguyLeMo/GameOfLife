#include "Render.h"

#include <GL/glut.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds

Render *Render::s_instance = nullptr;

Render::Render(int *argc, char **argv)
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
    const std::uint32_t winW = width * this->cell_pixel;
    const std::uint32_t winH = height * this->cell_pixel;
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(10, 10);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    this->window_id = glutCreateWindow("Game of Life");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)width, (GLdouble)height, 0.0);
    glutDisplayFunc(Render::display);
    draw_callback = std::move(draw_cb);
    update_callback = std::move(update_cb);
    glutTimerFunc(refresh_ms, Render::timer, 0);
}

void Render::start()
{
    glutMainLoop();
}

void Render::stop()
{
    glutHideWindow();
    glFinish();
    glutDestroyWindow(window_id);
    window_id = 0;
}

void Render::set_pixel(const GLint x, const GLint y)
{
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2i(x, y);
}

void Render::clear_pixel(const GLint x, const GLint y)
{
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2i(x, y);
    glVertex2i(x + 1, y);
    glVertex2i(x + 1, y + 1);
    glVertex2i(x, y + 1);
    glEnd();
}

void Render::display_impl() const
{
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(static_cast<GLfloat>(cell_pixel * 0.8)); // scale points with pixel size
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_POINTS);
    if (draw_callback)
    {
        draw_callback();
    }
    glEnd();
    glutSwapBuffers();
}

void Render::display()
{
    if (!s_instance)
        return;
    const auto begin = std::chrono::system_clock::now();
    s_instance->display_impl();
    const auto end = std::chrono::system_clock::now();
    std::cout << "Render time: " << std::chrono::duration_cast<TIME_DELTA_DURATION_TYPE>(end - begin) << std::endl;
}

void Render::timer(const int value)
{
    (void)value;
    if (!s_instance)
        return;
    if (s_instance->update_callback)
    {
        s_instance->update_callback();
    }
    glutPostRedisplay();
    glutTimerFunc(s_instance->refresh_ms, Render::timer, 0);
}