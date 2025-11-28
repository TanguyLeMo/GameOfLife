#include "Render.h"
#include "GameState.h"
#include <GL/glut.h>
#include <algorithm>

Render* Render::s_instance = nullptr;

Render::Render(int height, int width, int cellPixel, int refreshMs)
    : height(height), width(width), cell_pixel(cellPixel), refresh_ms(refreshMs), game_ptr(nullptr)
{}

void Render::my_init(int* argc, char** argv,  GameState* game)
{
    s_instance = this;
    game_ptr = game;
    glutInit(argc, argv);
    const std::uint32_t winW = std::max(100u, width * cell_pixel);
    const std::uint32_t winH = std::max(100u, height * cell_pixel);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(10, 10);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutCreateWindow("Game of Life");
    glClearColor(1.0f, 1.0f, 1.0f, 0.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)width, 0.0, (GLdouble)height);
    glutDisplayFunc(Render::display);

    if (game_ptr) {
        glutTimerFunc(refresh_ms, Render::timer, 0);
    }
    glutMainLoop();
}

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
    glClear(GL_COLOR_BUFFER_BIT);
    if (game_ptr) {
        game_ptr->render_board();
    }
    glFlush();
}

void Render::display()
{
    if (s_instance) s_instance->display_impl();
}

void Render::timer(int value)
{
    if (!s_instance || !s_instance->game_ptr) return;
    s_instance->game_ptr->next_generation();
    glutPostRedisplay();
    glutTimerFunc(s_instance->refresh_ms, Render::timer, 0);
}