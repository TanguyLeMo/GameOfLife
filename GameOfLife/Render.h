#pragma once
#include <GL/glut.h>

class Render {
public:
	Render(int height, int width, int cellPixel, int refreshMs);
	void myinit(int* argc, char** argv, class GameState* game);
	void displayImpl();
	void setPixel(GLint x, GLint y);
	void clearPixel(GLint x, GLint y);
	static void display();
	static void timer(int value);
private:
	int height;
	int width;
	int cellPixel;
	int refreshMs;
	class GameState* gamePtr;
	static Render* s_instance;
};