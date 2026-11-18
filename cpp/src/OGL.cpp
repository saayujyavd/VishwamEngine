/*
* Title : Vishwam
* Date : 13 - 09 -2026
* Author : Saayujya Deshpande
* Technology Used : Win32 SDK
* Programming Language : C++ Language
* References:
	1. Gokhale sir's live code
*/

// header files
#include <windows.h>

// OGL related headers
#include <gl/GL.h>
#include <gl/GLU.h>

// Vishwam engine header files
#include "../include/Vishwam.h"

class Ocean : public Vishwam
{
	static constexpr GLint numVertexX = 300;
	static constexpr GLint numVertexY = 300;
	static constexpr GLint numWaves = 12;
	GLfloat waveNum[numWaves], amplitude[numWaves];
	GLfloat dirX[numWaves], dirZ[numWaves];
	GLfloat phase[numWaves], omega[numWaves];
	Point vertices[numVertexX][numVertexY]{};
	vec3 normals[numVertexX][numVertexY]{};
	Color vertexCol[numVertexX][numVertexY]{};

	void draw(void) override
	{
		const GLfloat steep = 0.8f;
		GLfloat pX = 0.0f;
		Color sky(0.53f, 0.81f, 1.0f);

		// wave math (Gerstner waves)
		for (GLint x = 0; x < numVertexX; ++x, pX += 0.05f)
		{
			GLfloat pZ = 0.0f;
			for (GLint z = 0; z < numVertexY; ++z, pZ += 0.05f)
			{
				GLfloat vX = pX, vY = 0.0f, vZ = pZ;
				GLfloat nX = 0.0f, nY = 1.0f, nZ = 0.0f;

				for (GLint k = 0; k < numWaves; ++k)
				{
					GLfloat dX = dirX[k], dZ = dirZ[k];
					GLfloat S = dX * pX + dZ * pZ;
					GLfloat theta = waveNum[k] * S - omega[k] * currtime + phase[k];
					GLfloat q = steep / (waveNum[k] * amplitude[k] * numWaves);

					GLfloat cos_t = cosf(theta);
					GLfloat sin_t = sinf(theta);

					vX += q * amplitude[k] * dX * cos_t;
					vZ += q * amplitude[k] * dZ * cos_t;
					vY += amplitude[k] * sin_t;

					nX -= dX * waveNum[k] * amplitude[k] * cos_t;
					nZ -= dZ * waveNum[k] * amplitude[k] * cos_t;
					nY -= q * waveNum[k] * amplitude[k] * sin_t;
				}

				// Fresnels effect
				vec3 vertexDir = vec3(vX * sizeX + posX - eye.x, vY * sizeY + posY - eye.y,
					vZ * sizeZ + posZ - eye.z).unitv();
				vec3 norm = vec3(nX / sizeX, nY / sizeY, nZ / sizeZ).unitv();
				GLfloat fresnelFact = 1.0f + norm.dot(vertexDir);

				if (fresnelFact > 1.0f) fresnelFact = 1.0f;
				else if (fresnelFact < 0.0f) fresnelFact = 0.0f;

				// Schlick's approximation
				fresnelFact = powf(fresnelFact, 5.0f);

				vertexCol[x][z].x = sky.x * fresnelFact + color.x * (1.0f - fresnelFact);
				vertexCol[x][z].y = sky.y * fresnelFact + color.y * (1.0f - fresnelFact);
				vertexCol[x][z].z = sky.z * fresnelFact + color.z * (1.0f - fresnelFact);

				vertices[x][z] = Point(vX, vY, vZ);
				normals[x][z] = norm;
			}
		}
		glPushMatrix();
		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		for (GLint x = 0; x < numVertexX - 1; ++x)
		{
			glBegin(GL_TRIANGLE_STRIP);
			for (GLint z = 0; z < numVertexY; ++z)
			{
				glColor3f(vertexCol[x][z].x, vertexCol[x][z].y, vertexCol[x][z].z);
				glNormal3f(normals[x][z].x, normals[x][z].y, normals[x][z].z);
				glVertex3f(vertices[x][z].x, vertices[x][z].y, vertices[x][z].z);

				glColor3f(vertexCol[x + 1][z].x, vertexCol[x + 1][z].y, vertexCol[x + 1][z].z);
				glNormal3f(normals[x + 1][z].x, normals[x + 1][z].y, normals[x + 1][z].z);
				glVertex3f(vertices[x + 1][z].x, vertices[x + 1][z].y, vertices[x + 1][z].z);
			}
			glEnd();
		}
		glPopMatrix();
	}

public:
	Ocean(void)
	{
		for (GLint i = 0; i < numVertexX; ++i)
		{
			for (GLint j = 0; j < numVertexY; ++j)
			{
				vertices[i][j] = Point((GLfloat)i, 0.0f,
					(GLfloat)j);
				normals[i][j] = vec3(0.0f, 1.0f, 0.0f);
				vertexCol[i][j] = Color(0.0f, 0.0f, 1.0f);
			}
		}

		// params. for Gerstner waves
		const GLfloat twoPi = 6.283185f;
		const GLfloat medianAmp = 0.003f;
		const GLfloat medianWaveLen = 0.3f;
		const GLfloat slopeRatio = medianAmp / medianWaveLen;
		GLfloat windAng = randFloat(0.0f, twoPi);

		for (GLint k = 0; k < numWaves; ++k)
		{
			GLfloat waveLen = randFloat(medianWaveLen / 2.0f, medianWaveLen * 2.0f);
			GLfloat ang = windAng + randFloat(0.0f, 1.0f);

			waveNum[k] = twoPi / waveLen;
			dirX[k] = cosf(ang);
			dirZ[k] = sinf(ang);
			phase[k] = randFloat(0.0f, twoPi);
			amplitude[k] = waveLen * slopeRatio;
			omega[k] = sqrtf(9.8f * waveNum[k]);
		}
	}

	Vishwam* clone(void) override
	{
		return(new Ocean());
	}
};

class CatmullRom : public Vishwam
{
	// typedefs
	typedef struct
	{
		Point c0, c1, c2, c3;
	} Segment;
	typedef vector<Segment> Spline;

	// variables
	vector<Point> points;
	GLuint n;

	Spline spline(void)
	{
		// variables
		Spline spline;
		const GLfloat T = 0.5f, alpha = 0.5f;
		const GLfloat epsilon = 0.0001f;

		// code
		if ((n = (GLuint)(vertices.size() / 3)) < 2)
			return(spline);
		else
		{
			points.resize(n);
			for (GLuint i = 0; i < n; ++i)
			{
				points[i].x = vertices[i * 3 + 0];
				points[i].y = vertices[i * 3 + 1];
				points[i].z = vertices[i * 3 + 2];
			}
		}
		for (GLuint i = 0; i < n - 1; ++i)
		{
			GLfloat p_i_minus1x = (i == 0 ?
				points[i].x : points[i - 1].x);
			GLfloat p_i_minus1y = (i == 0 ?
				points[i].y : points[i - 1].y);
			GLfloat p_i_minus1z = (i == 0 ?
				points[i].z : points[i - 1].z);

			GLfloat p_i_plus2x = (i + 2 < n ?
				points[i + 2].x : points[i + 1].x);
			GLfloat p_i_plus2y = (i + 2 < n ?
				points[i + 2].y : points[i + 1].y);
			GLfloat p_i_plus2z = (i + 2 < n ?
				points[i + 2].z : points[i + 1].z);

			// knot intervals (dT, dTi_minus1 & dTi_plus1)
			GLfloat dT = fmaxf(powf(hypotf(hypotf(
				points[i + 1].x - points[i].x,
				points[i + 1].y - points[i].y),
				points[i + 1].z - points[i].z), alpha), epsilon);

			GLfloat dTi_minus1 = (i == 0 ?
				dT : fmaxf(powf(hypotf(hypotf(
					points[i].x - points[i - 1].x,
					points[i].y - points[i - 1].y),
					points[i].z - points[i - 1].z), alpha), epsilon));

			GLfloat dTi_plus1 = (i + 2 < n ?
				fmaxf(powf(hypotf(hypotf(
					points[i + 2].x - points[i + 1].x,
					points[i + 2].y - points[i + 1].y),
					points[i + 2].z - points[i + 1].z), alpha), epsilon) : dT);

			// calculate weighted tangents (Mi_x, Mi_y & Mi_z)
			GLfloat Mi_x = 2.0f * T * dT * (((points[i].x - p_i_minus1x)
				/ dTi_minus1) - ((points[i + 1].x - p_i_minus1x)
					/ (dTi_minus1 + dT)) + ((points[i + 1].x
						- points[i].x) / dT));
			GLfloat Mi_plus1x = 2.0f * T * dT * (((points[i + 1].x - points[i].x)
				/ dT) - ((p_i_plus2x - points[i].x)
					/ (dT + dTi_plus1)) + ((p_i_plus2x
						- points[i + 1].x) / dTi_plus1));

			GLfloat Mi_y = 2.0f * T * dT * (((points[i].y - p_i_minus1y)
				/ dTi_minus1) - ((points[i + 1].y - p_i_minus1y)
					/ (dTi_minus1 + dT)) + ((points[i + 1].y
						- points[i].y) / dT));
			GLfloat Mi_plus1y = 2.0f * T * dT * (((points[i + 1].y - points[i].y)
				/ dT) - ((p_i_plus2y - points[i].y)
					/ (dT + dTi_plus1)) + ((p_i_plus2y
						- points[i + 1].y) / dTi_plus1));

			GLfloat Mi_z = 2.0f * T * dT * (((points[i].z - p_i_minus1z)
				/ dTi_minus1) - ((points[i + 1].z - p_i_minus1z)
					/ (dTi_minus1 + dT)) + ((points[i + 1].z
						- points[i].z) / dT));
			GLfloat Mi_plus1z = 2.0f * T * dT * (((points[i + 1].z - points[i].z)
				/ dT) - ((p_i_plus2z - points[i].z)
					/ (dT + dTi_plus1)) + ((p_i_plus2z
						- points[i + 1].z) / dTi_plus1));

			Segment segment;
			segment.c0 = points[i];
			segment.c1 = Point(Mi_x, Mi_y, Mi_z);
			segment.c2.x = 3 * (points[i + 1].x - points[i].x) - 2 * Mi_x - Mi_plus1x;
			segment.c2.y = 3 * (points[i + 1].y - points[i].y) - 2 * Mi_y - Mi_plus1y;
			segment.c2.z = 3 * (points[i + 1].z - points[i].z) - 2 * Mi_z - Mi_plus1z;
			segment.c3.x = 2 * (points[i].x - points[i + 1].x) + Mi_x + Mi_plus1x;
			segment.c3.y = 2 * (points[i].y - points[i + 1].y) + Mi_y + Mi_plus1y;
			segment.c3.z = 2 * (points[i].z - points[i + 1].z) + Mi_z + Mi_plus1z;

			spline.push_back(segment);
		}
		return(spline);
	}

	void draw(void) override
	{
		// variables
		Spline currSpline = spline();

		// code
		glPushMatrix();
		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		glColor3f(color.x, color.y, color.z);
		glBegin(GL_LINE_STRIP);
		for (size_t i = 0; i < currSpline.size(); ++i)
		{
			Segment s = currSpline[i];
			for (GLfloat t = 0.0f; t <= 1.0f; t += 0.1f)
			{
				GLfloat x = s.c0.x + s.c1.x * t + s.c2.x * t * t + s.c3.x * t * t * t;
				GLfloat y = s.c0.y + s.c1.y * t + s.c2.y * t * t + s.c3.y * t * t * t;
				GLfloat z = s.c0.z + s.c1.z * t + s.c2.z * t * t + s.c3.z * t * t * t;
				glVertex3f(x, y, z);
			}
		}
		glEnd();
		glPopMatrix();
	}

public:
	CatmullRom(void)
	{
		vertices = vector<GLfloat>{
		0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0.0f, 3.0f, 0.0f, 1.0f };
		n = (GLuint)(vertices.size() / 3);
		bCanAddVertex = TRUE;
	}

	Vishwam* clone(void) override
	{
		return(new CatmullRom());
	}
};

void registerObjects(void)
{
	Vishwam::registerClass<Ocean>("Ocean");
	Vishwam::registerClass<CatmullRom>("Catmull-Rom Spline");
}
