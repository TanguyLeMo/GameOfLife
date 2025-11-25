#include "Render.h"
#include "GameState.h"
#include <GL/glut.h>
#include <algorithm>

Render* Render::s_instance = nullptr;

Render::Render(int height, int width, int cellPixel, int refreshMs)
    : height(height), width(width), cellPixel(cellPixel), refreshMs(refreshMs), gamePtr(nullptr)
{}

void Render::myinit(int* argc, char** argv, GameState* game)
{
    s_instance = this;
    gamePtr = game;
    glutInit(argc, argv);
    int winW = std::max(100, width * cellPixel);
    int winH = std::max(100, height * cellPixel);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(10, 10);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutCreateWindow("Game of Life");
    glClearColor(1.0f, 1.0f, 1.0f, 0.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (GLdouble)width, 0.0, (GLdouble)height);
    glutDisplayFunc(Render::display);

    if (gamePtr) {
        glutTimerFunc(refreshMs, Render::timer, 0);
    }
    glutMainLoop();
}

void Render::setPixel(GLint x, GLint y)
{
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2i(x,   y);
    glVertex2i(x+1, y);
    glVertex2i(x+1, y+1);
    glVertex2i(x,   y+1);
    glEnd();
}

void Render::clearPixel(GLint x, GLint y)
{
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2i(x,   y);
    glVertex2i(x+1, y);
    glVertex2i(x+1, y+1);
    glVertex2i(x,   y+1);
    glEnd();
}

void Render::displayImpl()
{
    glClear(GL_COLOR_BUFFER_BIT);
    if (gamePtr) {
        gamePtr->renderBoard();
    }
    glFlush();
}

void Render::display()
{
    if (s_instance) s_instance->displayImpl();
}

void Render::timer(int value)
{
    if (!s_instance || !s_instance->gamePtr) return;
    s_instance->gamePtr->nextGeneration();
    glutPostRedisplay();
    glutTimerFunc(s_instance->refreshMs, Render::timer, 0);
}