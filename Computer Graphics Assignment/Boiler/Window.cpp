#include "Window.hpp"
#include <memory>

Window* window = nullptr;

void Window::UpdateMouse(const int mouseX_, const int mouseY_) {
	if (mouseLocked) {
		SetCursorPos(int(float(width) * 0.5), int(float(height) * 0.5));
		return;
	}

	mouseX = mouseX_;
	mouseY = mouseY_;
}

void Window::ProcessMessages() {
	// Reset every frame
	mouseDeltaX = 0.0f;
	mouseDeltaY = 0.0f;

	UpdateMouseLock();

	MSG msg;
	ZeroMemory(&msg, sizeof(MSG));
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_DESTROY: {
			PostQuitMessage(0);
			exit(0);
			return 0;
		} case WM_CLOSE: {
			PostQuitMessage(0);
			exit(0);
			return 0;
		} case WM_KEYDOWN: {
			window->keys[(unsigned int)wParam] = true;
			return 0;
		} case WM_KEYUP: {
			window->keys[(unsigned int)wParam] = false;
			return 0;
		} case WM_LBUTTONDOWN: {
			window->UpdateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
			window->mouseButtons[0] = true;
			return 0;
		} case WM_LBUTTONUP: {
			window->UpdateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
			window->mouseButtons[0] = false;
			return 0;
		} case WM_RBUTTONDOWN: {
			window->UpdateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
			window->mouseButtons[1] = true;
			return 0;
		} case WM_RBUTTONUP: {
			window->UpdateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
			window->mouseButtons[1] = false;
			return 0;
		} case WM_MOUSEMOVE: {
			window->UpdateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
			return 0;
		} case WM_INPUT: { // Need for Mouse Input
			RAWINPUT raw = {};
			unsigned int size = sizeof(raw);

			GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
			if (raw.header.dwType == RIM_TYPEMOUSE && !(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
				window->mouseDeltaX += raw.data.mouse.lLastX;
				window->mouseDeltaY += raw.data.mouse.lLastY;
			}
			return DefWindowProc(hwnd, msg, wParam, lParam);
		} default: {
			return DefWindowProc(hwnd, msg, wParam, lParam);
		}
	}
}

void Window::Init(const std::string window_name, const int window_width, const int window_height, const int window_x, const int window_y) {
	// Initialize Window
	WNDCLASSEX wc;
	hinstance = GetModuleHandle(NULL);
	name = window_name;
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hinstance;
	wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
	wc.hIconSm = wc.hIcon;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = nullptr;
	std::wstring wname = std::wstring(name.begin(), name.end());
	wc.lpszClassName = wname.c_str();
	wc.cbSize = sizeof(WNDCLASSEX);
	RegisterClassEx(&wc);

	DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;

	hwnd = CreateWindowEx(WS_EX_APPWINDOW, wname.c_str(), wname.c_str(), style, window_x, window_y, window_width, window_height, nullptr, nullptr, hinstance, this);

	RECT r;
	GetClientRect(GetWindowHandler(), &r);

	width = r.right;
	height = r.bottom;
	
	// register mouse for raw input
	RAWINPUTDEVICE rid = {};
	rid.usUsagePage = 0x01; //generic desktop
	rid.usUsage = 0x02; //mouse
	rid.dwFlags = 0;
	rid.hwndTarget = hwnd;

	if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
		MessageBoxA(nullptr, "Raw input registration failed", "Error", 0);
	}

	window = this;
}

void Window::LockMouse(bool isLock) {
	if (isLock == mouseLocked) return;
	mouseLocked = isLock;

	ShowCursor(!isLock);
	if (!isLock) ClipCursor(nullptr);
}

void Window::UpdateMouseLock() {
	if (!mouseLocked) return;
	if (GetForegroundWindow() != hwnd) { ClipCursor(nullptr); return; }

	RECT rect;
	GetClientRect(hwnd, &rect);
	ClipCursor(&rect);
}