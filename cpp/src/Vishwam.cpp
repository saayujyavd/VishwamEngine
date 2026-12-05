/*
* Title : Vishwam Core
* Date : 13 - 09 -2026
* Author : Saayujya Deshpande
* Technology Used : Win32 SDK
* Programming Language : C++ Language
* References:
	1. Gokhale sir's live code
*/
#include "../include/Vishwam.h"
#include "../include/OGL.h"
#include "../include/Texture.h"
#include "../include/Light.h"

// link with OGL import library
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// global function prototypes
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
GLfloat randFloat(GLfloat, GLfloat);

// global variables
HWND ghwnd = NULL;
HDC ghdc = NULL;
HGLRC ghrc = NULL; // OGL Rendering context handle
BOOL bFullscreen = FALSE;
BOOL bActiveWindow = FALSE;
BOOL bEscapeKeyIsPressed = FALSE;
DWORD dwStyle;
WINDOWPLACEMENT wpPrev;
FILE* gpfile = NULL;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
	LPSTR lpszCmdLine, int iCmdShow)
{
	// function prototypes
	int initialize(void);
	void render(void);
	void update(void);
	void uninitialize(void);
	void enableConsole(void);
	void ImGuiUI(void);
	void ImGuiFrame(void);
	void initImGui(void);

	// variable declarations
	WNDCLASSEX wndclass;
	HWND hwnd = NULL;
	MSG msg;
	TCHAR szAppName[] = TEXT("RTR7_SVD");
	BOOL bDone = FALSE; // for game loop

	// code
	enableConsole();
	printf("console logging enabled\n");

	// create log file
	gpfile = fopen("log.txt", "w");
	if (gpfile == NULL)
	{
		MessageBox(NULL, TEXT("err: fopen() failed"),
			TEXT("Error"), MB_ICONERROR | MB_OK);
		exit(0);
	}
	else
		fprintf(gpfile, "SVD: Program started!\n");

	// WNDCLASSEX initialization
	wndclass.cbSize = sizeof(WNDCLASSEX);
	wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.lpfnWndProc = WndProc;
	wndclass.hInstance = hInstance;
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.lpszClassName = szAppName;
	wndclass.lpszMenuName = NULL;
	wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));

	// register above WNDCLASS
	RegisterClassEx(&wndclass);

	// centering
	int screenwidth = GetSystemMetrics(SM_CXSCREEN); // CX: x count
	int screenheight = GetSystemMetrics(SM_CYSCREEN); // CY: y count

	// create the window
	hwnd = CreateWindowEx(WS_EX_APPWINDOW,
		szAppName,
		TEXT("SAAYUJYA VISHWAKUMAR DESHPANDE"),
		WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN |
		WS_CLIPSIBLINGS | WS_VISIBLE,
		(screenwidth - WIN_WIDTH) / 2,
		(screenheight - WIN_HEIGHT) / 2,
		WIN_WIDTH,
		WIN_HEIGHT,
		NULL,
		NULL,
		hInstance,
		NULL);			/* In the process of window creation,
						 * Windows does what it has to do and
						 * calls WndProc() with 1st argument
						 * set to window handle and the 2nd
						 * set to WM_CREATE (the value 1).
						 * WndProc() processes WM_CREATE msg
						 * and returns controls back to Windows */

						 // set global window handle
	ghwnd = hwnd;

	int iResult = initialize();
	if (iResult != 0)
	{
		fprintf(gpfile, "err %d in WinMain(): initialize()\n",
			iResult);
		uninitialize();

		hwnd = NULL;
		return(iResult);
	}
	else
	{
		fprintf(gpfile, "initialize() in WinMain(): success\n");
	}

	// show window
	ShowWindow(hwnd, iCmdShow); /* Windows SENDS WndProc() WM_SIZE &
								 * WM_SHOWWINDOW messages */

	// update window to paint its background
	UpdateWindow(hwnd);	// Windows SENDS WM_PAINT msg. to WndProc()
	SetForegroundWindow(hwnd);
	SetFocus(hwnd);

	// game loop
	while (bDone == FALSE)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
				bDone = TRUE;
			else
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}
		else if (bActiveWindow == TRUE)
		{
			update(); // update
			ImGuiFrame();
			ImGuiUI();
			render(); // render
		}
	}
	return((int)msg.wParam);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg,
	WPARAM wParam, LPARAM lParam)
{
	// function prototypes
	void resize(int, int);
	void toggleFullscreen(void);
	void keyboard(unsigned char, int, int);
	void keyUp(unsigned char, int, int);
	void mouse(UINT, int, int);
	void uninitialize(void);

	// code
	if (ImGui_ImplWin32_WndProcHandler(hwnd, iMsg,
		wParam, lParam)) return(true);
	else
	{
		switch (iMsg)
		{
		case WM_CREATE:
			memset(&wpPrev, 0, sizeof(WINDOWPLACEMENT));
			wpPrev.length = sizeof(WINDOWPLACEMENT);
			break;

		case WM_SETFOCUS:
			bActiveWindow = TRUE;
			break;

		case WM_KILLFOCUS:
			bActiveWindow = FALSE;
			break;

		case WM_SIZE:
			resize(LOWORD(lParam), HIWORD(lParam));
			break;

		case WM_KEYDOWN:
			keyboard((unsigned char)wParam,
				LOWORD(lParam), HIWORD(lParam));
			break;

		case WM_KEYUP:
			keyUp((unsigned char)wParam,
				LOWORD(lParam), HIWORD(lParam));
			break;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_RBUTTONDOWN:
		case WM_RBUTTONUP:
		case WM_MBUTTONDOWN:
		case WM_MBUTTONUP:
		case WM_MOUSEMOVE:
			mouse(iMsg, LOWORD(lParam), HIWORD(lParam));
			break;

		case WM_CLOSE:
			uninitialize();
			break;

		case WM_DESTROY:
			FreeConsole();
			PostQuitMessage(0);
			break;

		default:
			break;
		}
		return(DefWindowProc(hwnd, iMsg, wParam, lParam));
	}
}

Point::Point() {}
Point::Point(GLfloat x, GLfloat y,
	GLfloat z) : x(x), y(y), z(z) {}

Point& Point::operator+=(Point& v)
{
	x += v.x;
	y += v.y;
	z += v.z;
	return(*this);
}
Point& Point::operator-=(Point& v)
{
	x -= v.x;
	y -= v.y;
	z -= v.z;
	return(*this);
}
Point Point::operator+(Point& v)
{
	return(Point(x + v.x,
		y + v.y, z + v.z));
}
Point Point::operator+(GLfloat f)
{
	return(Point(x + f,
		y + f, z + f));
}
Point Point::operator-(Point& v)
{
	return(Point(x - v.x,
		y - v.y, z - v.z));
}
Point Point::operator-(GLfloat f)
{
	return(Point(x - f,
		y - f, z - f));
}
Point Point::operator*(Point& v)
{
	return(Point(y * v.z - z * v.y,
		z * v.x - x * v.z, x * v.y
		- y * v.x));
}
Point Point::operator*(GLfloat f)
{
	return(Point(x * f, y * f, z * f));
}
GLfloat Point::magnitude(void)
{
	return(sqrtf(x * x + y * y +
		z * z));
}
GLfloat Point::dot(Point& v)
{
	return(x * v.x + y * v.y + z * v.z);
}
array<GLfloat, 3> Point::vect(void)
{
	array<GLfloat, 3> arr
		= { x, y, z };
	return(arr);
}
Point Point::unitv(void)
{
	GLfloat mag = magnitude();
	mag = mag <= 0.00001f ?
		0.1f : mag;
	return(Point(x / mag,
		y / mag, z / mag));
}
Point Point::randP(GLfloat min, GLfloat max)
{
	return(Point(randFloat(min, max),
		randFloat(min, max),
		randFloat(min, max)));
}

bool Vishwam::handleCollision(Vishwam& obj)
{
	Vishwam* objA = this;
	Vishwam* objB = &obj;
	Vishwam::Property prop = Vishwam::NO_COLLISION;

	if (objA->property == Vishwam::HANDLE_COLLISION &&
		objB->property == Vishwam::HANDLE_COLLISION)
	{
		prop = Vishwam::HANDLE_COLLISION;
	}
	else if ((objA->property == Vishwam::TEST_COLLISION
		&& objB->property == Vishwam::HANDLE_COLLISION)
		|| (objB->property == Vishwam::TEST_COLLISION
			&& objA->property == Vishwam::HANDLE_COLLISION))
	{
		prop = Vishwam::TEST_COLLISION;
	}
	else if (objA->property == Vishwam::TEST_COLLISION
		&& objB->property == Vishwam::TEST_COLLISION)
	{
		prop = Vishwam::TEST_COLLISION;
	}
	else return(false);

	GLfloat leftA = objA->posX - objA->sizeX / 4.0f;
	GLfloat rightA = objA->posX + objA->sizeX / 4.0f;
	GLfloat bottomA = objA->posY - objA->sizeY / 4.0f;
	GLfloat topA = objA->posY + objA->sizeY / 4.0f;
	GLfloat rearA = objA->posZ - objA->sizeZ / 4.0f;
	GLfloat frontA = objA->posZ + objA->sizeZ / 4.0f;

	GLfloat leftB = objB->posX - objB->sizeX / 4.0f;
	GLfloat rightB = objB->posX + objB->sizeX / 4.0f;
	GLfloat bottomB = objB->posY - objB->sizeY / 4.0f;
	GLfloat topB = objB->posY + objB->sizeY / 4.0f;
	GLfloat rearB = objB->posZ - objB->sizeZ / 4.0f;
	GLfloat frontB = objB->posZ + objB->sizeZ / 4.0f;

	if (objB->bIsBounding)
	{
		GLfloat pushX = 0, pushZ = 0;

		if (leftA < leftB)
			pushX = leftB - leftA;
		else if (rightA > rightB)
			pushX = rightB - rightA;

		if (rearA < rearB)
			pushZ = rearB - rearA;
		else if (frontA > frontB)
			pushZ = frontB - frontA;

		if (pushX == 0 && pushZ == 0)
			return false;

		if (prop == Vishwam::TEST_COLLISION)
			return true;

		objA->posX += pushX;
		objA->posZ += pushZ;
		return(true);
	}
	else
	{
		if ((leftA < rightB && rightA > leftB) &&
			(bottomA < topB && topA > bottomB) &&
			(rearA < frontB && frontA > rearB))
		{
			if (prop == Vishwam::TEST_COLLISION)
				return(true);

			GLfloat overlapX = fmin(rightA, rightB)
				- fmax(leftA, leftB);
			GLfloat overlapY = fmin(topA, topB)
				- fmax(bottomA, bottomB);
			GLfloat overlapZ = fmin(frontA, frontB)
				- fmax(rearA, rearB);

			if (overlapX <= overlapY &&
				overlapX <= overlapZ)
			{
				if (objA->posX >= objB->posX)
					objA->posX += overlapX;
				else
					objA->posX -= overlapX;
			}
			else if (overlapY <= overlapX
				&& overlapY <= overlapZ)
			{
				if (objA->posY >= objB->posY)
					objA->posY += overlapY;
				else
					objA->posY -= overlapY;
			}
			else
			{
				if (objA->posZ >= objB->posZ)
					objA->posZ += overlapZ;
				else
					objA->posZ -= overlapZ;
			}
			return(true);
		}
	}
	return(false);
}

void Vishwam::updateObject(void) {}
void Vishwam::imguiUI(void) {}

Vishwam::Vishwam(Property prop) : property(prop)
{
	if (property == TEST_COLLISION ||
		property == HANDLE_COLLISION)
	{
		left = posX - sizeX / 4.0f;
		right = posX + sizeX / 4.0f;
		bottom = posY - sizeY / 4.0f;
		top = posY + sizeY / 4.0f;
		rear = posZ - sizeZ / 4.0f;
		front = posZ + sizeZ / 4.0f;
	}
}

Vishwam::Vishwam(Vishwam& copy)
{
	bIsBounding = copy.bIsBounding;
	property = copy.property;
	color = copy.color;
	alpha = copy.alpha;
	ang = copy.ang;
	vertices = copy.vertices;
	posX = copy.posX; posY = copy.posY; posZ = copy.posZ;
	sizeX = copy.sizeX; sizeY = copy.sizeY; sizeZ = copy.sizeZ;
	axisX = copy.axisX; axisY = copy.axisY; axisZ = copy.axisZ;
	left = copy.left; right = copy.right;
	bottom = copy.bottom; top = copy.top;
	rear = copy.rear; front = copy.front;
}

void Vishwam::drawObjects(vector<Vishwam*>& objects)
{
	objs = &objects;
	for (int i = 0; i < objects.size(); ++i)
	{
		objects[i]->draw();
		objects[i]->updateObject();
	}
}

void Vishwam::handleCollisionsOf(Vishwam& object)
{
	if (objs == nullptr)
		return;

	object.draw();
	for (int i = 0; i < objs->size(); ++i)
		object.handleCollision(*(*objs)[i]);
	object.updateObject();
}

void Vishwam::popBack(vector<Vishwam*>& objects)
{
	if (objects.size() > 0)
	{
		delete objects.back();
		objects.pop_back();
	}
}

void Vishwam::emptyObjVect(vector<Vishwam*>& objects)
{
	for (int i = 0; i < objects.size(); ++i)
		delete objects[i];
	objects.clear();
}

Vishwam::~Vishwam() {}
