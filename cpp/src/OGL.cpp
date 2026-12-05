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
#include "../include/Light.h"
#include "../include/Texture.h"
#include "../include/Fog.h"

/*
 public virtual: if classes B and C
 both inherit from A, and D inherits
 from both B and C, then D will contain
 2 separate copies of A. Using virtual
 ensures D contains only a single,
 shared instance of A.
*/
class Light : public virtual Vishwam
{
public:
	GLfloat pos[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	GLfloat col[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat shininess = 20.0f, specular = 0.5f;
	GLfloat ambient = 0.3f;
	GLUquadric* quadric = nullptr;

	void draw(void) override
	{
		pos[0] = posX; pos[1] = posY; pos[2] = posZ;
		col[0] = color.x; col[1] = color.y;
		col[2] = color.z; col[3] = alpha;

		glPushMatrix();
		glColor3fv(col);
		glTranslatef(pos[0], pos[1], pos[2]);
		glDisable(GL_LIGHT0);
		gluSphere(quadric, 0.1, 10, 10);
		glEnable(GL_LIGHT0);
		glPopMatrix();

		light(pos, col, shininess, specular, ambient);
	}

public:
	Light()
	{
		initLight();
		quadric = gluNewQuadric();
	}

	void imguiUI(void) override
	{
		float shini = (float)shininess;
		float specul = (float)specular;
		float amb = (float)ambient;

		ImGui::PushID("Properties");
		if (ImGui::SliderFloat("Shininess", &shini, 0.0f, 100.0f))
			shininess = shini;
		if (ImGui::SliderFloat("Specular", &specul, 0.0f, 1.0f))
			specular = specul;
		if (ImGui::SliderFloat("Ambient", &amb, 0.0f, 1.0f))
			ambient = amb;
		ImGui::PopID();
	}

	Vishwam* clone() override
	{
		return(new Light());
	}

	~Light()
	{
		if (quadric)
		{
			gluDeleteQuadric(quadric);
			quadric = nullptr;
		}
		uninitLight();
	}
};

class Fog : public Vishwam
{
	Color clearCol = Color(1.0f, 1.0f, 1.0f);
	GLfloat col[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

public:
	Fog(void) {}
	Fog(Color clearColor) : clearCol(clearColor) {}

	void draw(void) override
	{
		glPushMatrix();
		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		
		col[0] = color.x; col[1] = color.y;
		col[2] = color.z;

		fog(col, 0.01f, 1.0f, 2.0f);
		glPopMatrix();
	}

	Vishwam* clone(void)
	{
		return(new Fog(clearCol));
	}

	~Fog(void)
	{
		uninitFog(clearCol.x, clearCol.y, clearCol.z, 1.0f);
	}
};

class Sky : public virtual Vishwam
{
	// variables
	GLUquadric* quadric = nullptr;
	GLuint texture = 0;

public:
	void draw(void) override
	{
		glPushMatrix();
		glBindTexture(GL_TEXTURE_2D, texture);

		glColor4f(color.x, color.y, color.z, alpha);
		glTranslatef(posX, posY, posZ);
		glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
		glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		gluSphere(quadric, 1.0, 32, 24);

		glBindTexture(GL_TEXTURE_2D, 0);
		glPopMatrix();
	}

	Sky(void)
	{
		quadric = gluNewQuadric();
		texture = initTex("./rsc/SkyTexture.bmp");

		glEnable(GL_TEXTURE_2D);
		gluQuadricTexture(quadric, GL_TRUE);
		gluQuadricOrientation(quadric, GLU_INSIDE);

		sizeX = 900.0f;
		sizeY = 900.0f;
		sizeZ = 900.0f;
		color = Color(1.0f, 1.0f, 1.0f);
	}

	~Sky(void)
	{
		if (quadric)
		{
			gluDeleteQuadric(quadric);
			quadric = nullptr;
		}
		glDisable(GL_TEXTURE_2D);
	}

	Vishwam* clone(void) override
	{
		return(new Sky());
	}
};

class Ocean : public virtual Vishwam
{
	static constexpr GLint numVertexX = 300;
	static constexpr GLint numVertexY = 300;
	static constexpr GLint numWaves = 12;
	const GLfloat steep = 0.8f;
	GLfloat waveNum[numWaves], amplitude[numWaves];
	GLfloat dirX[numWaves], dirZ[numWaves], q[numWaves];
	GLfloat phase[numWaves], omega[numWaves];
	Point vertices[numVertexX][numVertexY]{};
	vec3 normals[numVertexX][numVertexY]{};
	Color vertexCol[numVertexX][numVertexY]{};
	Sky* sky = nullptr;

public:
	void draw(void) override
	{
		GLfloat pX = 0.0f;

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

					GLfloat cos_t = cosf(theta);
					GLfloat sin_t = sinf(theta);

					vX += q[k] * amplitude[k] * dX * cos_t;
					vZ += q[k] * amplitude[k] * dZ * cos_t;
					vY += amplitude[k] * sin_t;

					nX -= dX * waveNum[k] * amplitude[k] * cos_t;
					nZ -= dZ * waveNum[k] * amplitude[k] * cos_t;
					nY -= q[k] * waveNum[k] * amplitude[k] * sin_t;
				}

				// Fresnels effect
				vec3 vertexDir = vec3(vX * sizeX + posX - eye.x, vY * sizeY + posY - eye.y,
					vZ * sizeZ + posZ - eye.z).unitv();
				vec3 norm = vec3(nX / sizeX, nY / sizeY, nZ / sizeZ).unitv();
				GLfloat fresnelFact = clamp<GLfloat>(1.0f + norm.dot(vertexDir), 0.0f, 1.0f);

				// Schlick's approximation
				fresnelFact = powf(fresnelFact, 5.0f);

				vertexCol[x][z].x = sky->color.x * fresnelFact + color.x * (1.0f - fresnelFact);
				vertexCol[x][z].y = sky->color.y * fresnelFact + color.y * (1.0f - fresnelFact);
				vertexCol[x][z].z = sky->color.z * fresnelFact + color.z * (1.0f - fresnelFact);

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

	Ocean(void)
	{
		// set ocean's original color
		color = Color(0.0f, 0.4667f, 0.7451f);

		// get the sky class object
		if ((sky = getChildObj<Sky>()) == nullptr)
		{
			sky = new Sky();
			sky->color = Color(0.529f, 0.808f, 0.922f);
		}

		for (GLint i = 0; i < numVertexX; ++i)
		{
			for (GLint j = 0; j < numVertexY; ++j)
			{
				vertices[i][j] = Point((GLfloat)i, 0.0f,
					(GLfloat)j);
				normals[i][j] = vec3(0.0f, 1.0f, 0.0f);
				vertexCol[i][j] = color;
			}
		}

		// params. for Gerstner waves
		const GLfloat twoPi = 6.283185f;
		const GLfloat medianAmp = 0.002f;
		const GLfloat medianWaveLen = 0.7f;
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
			q[k] = steep / (waveNum[k] * amplitude[k] * numWaves);
		}
	}

	Vishwam* clone(void) override
	{
		return(new Ocean());
	}
};

class Splines : public Vishwam
{
	// typedefs
	typedef struct
	{
		Point c0, c1, c2, c3;
	} Segment;
	typedef vector<Segment> Spline;

	// variables
	BOOL bFollowPath = FALSE;
	vector<Point> points;
	Spline spline;
	GLuint n;

	Spline catmullRom(void)
	{
		// variables
		Spline s;
		const GLfloat T = 0.5f, alpha = 0.5f;
		const GLfloat epsilon = 0.0001f;

		// code
		if ((n = (GLuint)(vertices.size() / 3)) < 2)
			return(s);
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

			s.push_back(segment);
		}
		return(s);
	}

	void draw(void) override
	{
		// variables
		Spline currSpline = catmullRom();

		// code
		spline = currSpline;

		glPushMatrix();
		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		glColor3f(color.x, color.y, color.z);
		glBegin(GL_LINE_STRIP);
		for (size_t i = 0; i < currSpline.size(); ++i)
		{
			Segment seg = currSpline[i];
			for (GLfloat t = 0.0f; t <= 1.0f; t += 0.1f)
			{
				GLfloat x = seg.c0.x + seg.c1.x * t + seg.c2.x * t * t + seg.c3.x * t * t * t;
				GLfloat y = seg.c0.y + seg.c1.y * t + seg.c2.y * t * t + seg.c3.y * t * t * t;
				GLfloat z = seg.c0.z + seg.c1.z * t + seg.c2.z * t * t + seg.c3.z * t * t * t;
				glVertex3f(x, y, z);
			}
		}
		glEnd();
		glPopMatrix();
	}

	Point worldCoordOf(Point p)
	{
		// variables
		GLfloat m[16];

		// code
		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);

		glGetFloatv(GL_MODELVIEW_MATRIX, m);
		glPopMatrix();

		return(Point(
			m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12] * 1.0f,
			m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13] * 1.0f,
			m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14] * 1.0f));
	}

	void updateObject(void) override
	{
		if (bFollowPath)
		{
			static BOOL bStarted = FALSE;
			static GLuint segIdx = 0;
			static GLfloat startTime = 0.0f;
			static GLfloat t = 0.0f;

			if (bStarted == FALSE)
			{
				startTime = currtime;
				bStarted = TRUE;
			}
			t = currtime - startTime;

			if (t >= 1.0f)
			{
				t = 0.0f;
				startTime = currtime;
				++segIdx;
			}
			if (segIdx == spline.size())
			{
				segIdx = 0;
				bStarted = FALSE;
				bFollowPath = FALSE;
			}
			else
			{
				Segment seg = spline[segIdx];
				GLfloat x = seg.c0.x + seg.c1.x * t + seg.c2.x * t * t + seg.c3.x * t * t * t;
				GLfloat y = seg.c0.y + seg.c1.y * t + seg.c2.y * t * t + seg.c3.y * t * t * t;
				GLfloat z = seg.c0.z + seg.c1.z * t + seg.c2.z * t * t + seg.c3.z * t * t * t;
				eye = worldCoordOf(Point(x, y, z));
			}
		}
	}

public:
	Splines(void)
	{
		vertices = vector<GLfloat>{
		0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0.0f, 3.0f, 0.0f, 1.0f };
		n = (GLuint)(vertices.size() / 3);
	}

	void imguiUI(void) override
	{
		if(ImGui::Button("Add vertex"))
		{
			vertices.push_back(vertices[vertices.size() - 3] + 1.0f);
			vertices.push_back(0.0f);
			vertices.push_back(vertices[vertices.size() - 1]);
		}

		ImGui::SameLine(0.0f, 20.0f);
		if (ImGui::Button("Follow path"))
			bFollowPath = TRUE;
	}

	Vishwam* clone(void) override
	{
		return(new Splines());
	}
};

class Terrain : public Vishwam
{
	// variables
	static constexpr GLint numVertex = 64;
	Point vertices[numVertex][numVertex]{};
	vec3 normals[numVertex][numVertex]{};
	GLfloat height = 4.0f, radius = 10.0f;

	// function definitions
	void draw(void) override
	{
		glPushMatrix();
		glTranslatef(posX, posY, posZ);
		glRotatef(ang, axisX, axisY, axisZ);
		glScalef(sizeX, sizeY, sizeZ);
		glColor3f(0.9569f, 0.6431f, 0.3765f);
		for (GLint x = 0; x < numVertex - 1; ++x)
		{
			glBegin(GL_TRIANGLE_STRIP);
			for (GLint z = 0; z < numVertex; ++z)
			{
				glNormal3f(normals[x][z].x, normals[x][z].y, normals[x][z].z);
				glVertex3f(vertices[x][z].x, vertices[x][z].y, vertices[x][z].z);

				glNormal3f(normals[x + 1][z].x, normals[x + 1][z].y, normals[x + 1][z].z);
				glVertex3f(vertices[x + 1][z].x, vertices[x + 1][z].y, vertices[x + 1][z].z);
			}
			glEnd();
		}
		glPopMatrix();
	}

	void genHeightMap(void)
	{
		for (GLint i = 0; i < numVertex; ++i)
		{
			for (GLint j = 0; j < numVertex; ++j)
			{
				GLfloat& x = vertices[i][j].x;
				GLfloat& y = vertices[i][j].y;
				GLfloat& z = vertices[i][j].z;

				x = (posX - sizeX) + (2.0f * sizeX / numVertex) * i;
				z = (posZ - sizeZ) + (2.0f * sizeZ / numVertex) * j;
				y = height * expf(-(x * x + z * z)
					/ (radius * radius));

				GLfloat nX = 2 * x * y / (radius * radius);
				GLfloat nZ = 2 * z * y / (radius * radius);

				normals[i][j] = vec3(nX, 1.0f, nZ).unitv();
			}
		}
	}

public:
	Terrain(void)
	{
		// generate the height map
		genHeightMap();
	}

	void imguiUI(void) override
	{
		if (ImGui::SliderFloat("Height", &height, 0.0f, 100.0f, "%.3f"))
			genHeightMap();
		if (ImGui::SliderFloat("Radius", &radius, 0.0f, 100.0f, "%.3f"))
			genHeightMap();
	}

	Vishwam* clone(void) override
	{
		return(new Terrain());
	}

	~Terrain(void)
	{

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
	}

	Vishwam* clone(void) override
	{
		return(new CatmullRom());
	}
};

class Scene1 : public Vishwam
{
	// variables
	Light* light = nullptr;
	Sky* sky = nullptr;
	Ocean* ocean = nullptr;

	void draw(void) override
	{
		light->draw();
		sky->draw();
		ocean->draw();
	}

public:
	Scene1(void)
	{
		light = new Light();
		light->color = Color(1.0f, 1.0f, 1.0f);

		sky = new Sky();
		sky->color = Color(1.0f, 1.0f, 1.0f);

		ocean = new Ocean();
		ocean->color = Color(0.0f, 0.482f, 0.573f);

		bDefImguiUI = FALSE;
	}

	void imguiUI(void)
	{
		propsEdit(light, "Light");
		propsEdit(sky, "Sky");
		propsEdit(ocean, "Ocean");
	}

	void propsEdit(Vishwam* obj, string name)
	{
		// code
		ImGui::PushID(name.c_str());

		if (ImGui::CollapsingHeader((name + " properties").c_str(),
			ImGuiTreeNodeFlags_DefaultOpen))
		{
			transformControls(obj->posX, obj->posY, obj->posZ,
				obj->ang, obj->axisX, obj->axisY, obj->axisZ,
				obj->sizeX, obj->sizeY, obj->sizeZ);

			if (ImGui::CollapsingHeader("Color:"))
			{
				ImGui::PushID("color");

				float col[3] = { obj->color.x, obj->color.y, obj->color.z };
				if (ImGui::ColorEdit3("##color", col))
				{
					obj->color.x = col[0];
					obj->color.y = col[1];
					obj->color.z = col[2];
				}
				ImGui::PopID();
			}
		}
		ImGui::PopID();
	}

	void transformControls(GLfloat& px, GLfloat& py, GLfloat& pz,
		GLfloat& a, GLfloat& ax, GLfloat& ay, GLfloat& az,
		GLfloat& sx, GLfloat& sy, GLfloat& sz)
	{
		if (ImGui::CollapsingHeader("Translate:"))
		{
			ImGui::PushID("translate");
			ImGui::SliderFloat("X", &px, -100.0f, 100.0f);
			ImGui::SliderFloat("Y", &py, -100.0f, 100.0f);
			ImGui::SliderFloat("Z", &pz, -100.0f, 100.0f);
			ImGui::PopID();
		}

		if (ImGui::CollapsingHeader("Rotate:"))
		{
			ImGui::PushID("rotate");
			ImGui::SliderFloat("ang", &a, 0.0f, 360.0f);
			ImGui::SliderFloat("X axis", &ax, 0.0f, 1.0f);
			ImGui::SliderFloat("Y axis", &ay, 0.0f, 1.0f);
			ImGui::SliderFloat("Z axis", &az, 0.0f, 1.0f);
			ImGui::PopID();
		}

		if (ImGui::CollapsingHeader("Scale:"))
		{
			ImGui::PushID("scale");
			ImGui::SliderFloat("X", &sx, -100.0f, 100.0f);
			ImGui::SliderFloat("Y", &sy, -100.0f, 100.0f);
			ImGui::SliderFloat("Z", &sz, -100.0f, 100.0f);
			ImGui::PopID();
		}
	}

	Vishwam* clone(void) override
	{
		return(new Scene1());
	}

	~Scene1(void)
	{
		delete ocean;
		delete sky;
		delete light;
	}
};

void registerObjects(void)
{
	Vishwam::registerClass<Scene1>("Scene 1");
	Vishwam::registerClass<Light>("Light");
	Vishwam::registerClass<Fog>("Fog");
	Vishwam::registerClass<Sky>("Sky sphere");
	Vishwam::registerClass<Ocean>("Ocean");
	Vishwam::registerClass<Splines>("Spline");
	Vishwam::registerClass<Terrain>("Terrain");
	Vishwam::registerClass<CatmullRom>("Catmull-Rom Spline");
}
