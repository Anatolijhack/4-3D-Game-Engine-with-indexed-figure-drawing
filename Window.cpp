#include "Window.h"
#include "Game.h"
HWND Window::hWnd = nullptr;
LRESULT CALLBACK WinProc(HWND hWnd, UINT uMessage, WPARAM wParam, LPARAM lParam)
{
	Game* gameOn = reinterpret_cast<Game*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
	switch (uMessage)
	{
	case WM_CREATE:
	{
		LPCREATESTRUCT result = (LPCREATESTRUCT)lParam;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)result->lpCreateParams);
		
		return 0;
	}
	case WM_SIZE:
	{
		int height = HIWORD(lParam);
		int weidth = LOWORD(lParam);
		return 0;


	}
	case WM_PAINT:
	{
		if (gameOn != nullptr)
		{
			gameOn->OnUpdate();
			gameOn->OnRender();
		}
		return 0;
	}
	case WM_DESTROY:
	{
		Game* game = (Game*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
		game->OnDestroy();
		::PostQuitMessage(0);
		return 0;
	}
	default:
	  return ::DefWindowProcW(hWnd, uMessage, wParam, lParam);
	}
	return ::DefWindowProc(hWnd, uMessage, wParam, lParam);
}


Window::Window()
{
}
int Window::Run(IDX* game, HINSTANCE hInstance, int cmdShow)
{
	hInstance = GetModuleHandle(nullptr);
	WNDCLASSEX wnd = {sizeof(WNDCLASSEX)};
	wnd.style = CS_HREDRAW | CS_VREDRAW;
	wnd.hInstance = hInstance;
	wnd.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wnd.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wnd.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wnd.lpszClassName = L"WindowClass";
	wnd.lpfnWndProc = &WinProc;
	::RegisterClassEx(&wnd);

	RECT r = { 0,0,(LONG)game->GetWidth(), (LONG)game->GetHeight() };
	AdjustWindowRect(&r, WS_POPUP, FALSE);
	hWnd = CreateWindow(wnd.lpszClassName, game->GetName(), WS_POPUP,
		CW_USEDEFAULT, CW_USEDEFAULT,
		r.right - r.left, r.bottom - r.top,
		nullptr, nullptr, hInstance, game);

	game->OnInit();
	ShowWindow(hWnd, cmdShow);

	MSG msg = {};
	while (msg.message != WM_QUIT)
	{
		if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			game->OnUpdate();
			game->OnRender();
		}
	}

	return static_cast<int>(msg.wParam);

}
int Window::Init()
{
	WNDCLASSEX wc = {};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.cbClsExtra = NULL;
	wc.cbWndExtra = NULL;
	wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
	wc.hCursor = LoadCursor(NULL, IDC_HAND);
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	wc.hInstance = NULL;   //HINSTANCE
	wc.lpszClassName = L"WindowClass";
	wc.lpszMenuName = nullptr;
	wc.style = NULL;
	wc.lpfnWndProc = &WinProc;

	if (!::RegisterClassEx(&wc))
	{
		return false;
	}

	hWnd = CreateWindowEx(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE, L"WindowClass", L"ConsoleEngine", WS_POPUP, CW_USEDEFAULT, CW_USEDEFAULT, 1920, 1080, NULL, NULL, NULL, this);


	if (!hWnd)
	{
		throw std::runtime_error("Window::Init()  failed");
	}

	::ShowWindow(hWnd,SW_SHOW);
	::UpdateWindow(hWnd);

	isRun = true;

	return true;
}

bool Window::Release()
{
	if (!::DestroyWindow(hWnd))
		return false;

	return true;
}

bool Window::Broadcast()
{
	MSG messge;

	while (::PeekMessage(&messge, NULL, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&messge);
		DispatchMessage(&messge);
	}
	this->OnUpdate();
	Sleep(1);
	return true;
}

void Window::OnCreate()
{
}

void Window::OnUpdate()
{
}

void Window::OnDestroy()
{
	isRun = false;
}

bool Window::isWindowRun()
{
	return  isRun;
}

Window::~Window()
{
}
