#pragma once
#include <Windows.h>
#include <stdexcept>
#include "IDX.h"
class Window
{
public:
	Window();
	int  Init();
	bool Release();
	bool Broadcast();
	static int  Run(IDX* idGame, HINSTANCE hInstance, int CmdShow);
	static HWND GetHwnd() { return hWnd; }
	virtual void OnCreate();
	virtual void OnUpdate();
	virtual void OnDestroy();
	bool isWindowRun();
	~Window();
protected:
    static HWND hWnd;
	bool isRun = false;

};