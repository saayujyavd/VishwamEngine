#include "../include/Fog.h"

void fog(GLfloat color[], GLfloat dens, GLfloat start, GLfloat end)
{
	glEnable(GL_FOG);

	glFogi(GL_FOG_MODE, GL_EXP);
	glFogfv(GL_FOG_COLOR, color);
	glFogf(GL_FOG_DENSITY, dens);
	
	glHint(GL_FOG_HINT, GL_DONT_CARE);
	glFogf(GL_FOG_START, start);
	glFogf(GL_FOG_END, end);
	glClearColor(color[0], color[1], color[2], color[3]);
}

void uninitFog(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
	glDisable(GL_FOG);
	glClearColor(r, g, b, a);
}
