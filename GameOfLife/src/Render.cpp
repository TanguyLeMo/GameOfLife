#include "../Include/GameOfLife/Render.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds

#include <mpi.h>     
#include <cstdint>    
#include <atomic>

extern std::atomic<bool> shutdown_requested;

static void on_close()
{
    shutdown_requested.store(true, std::memory_order_relaxed);
    glutLeaveMainLoop();
}

Render *Render::s_instance = nullptr;

Render::Render(int *argc, char **argv)
    : height(0), width(0), cell_pixel(0), refresh_ms(0), draw_callback(nullptr), update_callback(nullptr), window_id(0), pos_h(0), pos_w(0), show_h(0), show_w(0)
{
    s_instance = this;
    glutInit(argc, argv);
}

void Render::myregister(int height, int width, int cell_pixel, int refresh_ms, std::function<void(std::int32_t pos_h, std::int32_t pos_w, std::int32_t show_h, std::int32_t show_w)> draw_cb, std::function<void()> update_cb)
{
    this->height = height;
    this->width = width;
    this->show_h = height;
    this->show_w = width;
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
    glPointSize(static_cast<GLfloat>(cell_pixel * 0.8));
    glutDisplayFunc(Render::display);
    glutKeyboardFunc(Render::keyboard);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutCloseFunc(on_close);
    draw_callback = std::move(draw_cb);
    update_callback = std::move(update_cb);
    glutTimerFunc(refresh_ms, Render::timer, 0);
}

void Render::start()
{
    glutMainLoop();
    if (shutdown_requested.load(std::memory_order_relaxed)) {
        int rank = 0, world_size = 1;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        MPI_Comm_size(MPI_COMM_WORLD, &world_size);

        if (rank == 0) {
            uint32_t stop_dim[2] = { 0, 0 };
            for (int r = 1; r < world_size; ++r)
                MPI_Send(stop_dim, 2, MPI_UINT32_T, r, 0, MPI_COMM_WORLD);
        }

        std::cout << "calling MPI_Finalize()\n" << std::flush;
        MPI_Finalize();
        std::exit(0);
    }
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

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)show_w, (GLdouble)show_h, 0.0);
    glMatrixMode(GL_MODELVIEW);

    float zoom_factor = static_cast<float>(width) / static_cast<float>(show_w);
    glPointSize(static_cast<GLfloat>(cell_pixel * 0.8f * zoom_factor));

    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_POINTS);
    if (draw_callback)
    {
        draw_callback(pos_h, pos_w, show_h, show_w);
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

void Render::keyboard(unsigned char key, int x, int y)
{
    std::cout << "Key pressed: " << key << std::endl;
    if (key == 'w')
    {
        s_instance->pos_h -= 1;
    }
    else if (key == 'a')
    {
        s_instance->pos_w -= 1;
    }
    else if (key == 's')
    {
        s_instance->pos_h += 1;
    }
    else if (key == 'd')
    {
        s_instance->pos_w += 1;
    }
    else if (key == 'i')
    {
        s_instance->show_h = std::max(1, s_instance->show_h - 1);
        s_instance->show_w = std::max(1, s_instance->show_w - 1);
    }
    else if (key == 'o')
    {
        s_instance->show_h += 1;
        s_instance->show_w += 1;
    }
    else if(key == 'q') {
        shutdown_requested.store(true, std::memory_order_relaxed);
        glutLeaveMainLoop();
    }
}