#include "AppWindow.h"
#include "Window.h"
#include "Game2.h"

int main()
{
	Game2 gameTriangle(1920, 1080, L"CosmoEngine");
	int CmdShow = SW_SHOW;
	HINSTANCE hInstance = nullptr;
	return Window::Run(&gameTriangle, hInstance, CmdShow);
}