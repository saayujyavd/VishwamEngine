#ifndef FOG_H
#define FOG_H

// header files
#include <windows.h>
using namespace std;

// OGL related headers
#include <gl/GL.h>
#include <gl/GLU.h>

void fog(GLfloat[], GLfloat, GLfloat, GLfloat);
void uninitFog(GLfloat, GLfloat, GLfloat, GLfloat);

#endif