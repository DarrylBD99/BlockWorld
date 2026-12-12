#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef WINDOW_GET_X_LPARAM
#define WINDOW_GET_X_LPARAM( lp ) (( int )( short ) LOWORD( lp ))
#endif

#ifndef WINDOW_GET_Y_LPARAM
#define WINDOW_GET_Y_LPARAM( lp ) (( int )( short ) HIWORD( lp ))
#endif

#include <Windows.h>
#include <string>

class Window {
private:
	bool keys[256] = {};
	int mouseX = 0, mouseY = 0;
	float mouseDeltaX = 0.0f, mouseDeltaY = 0.0f;
	
	bool mouseButtons[3] = {};
	bool mouseLocked = false;

	int width = 0, height = 0;

	HWND hwnd = nullptr;
	HINSTANCE hinstance = {};

	std::string name = "";

public:
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	
	void UpdateMouse(const int mouseX_, const int mouseY_);
	void ProcessMessages();
	void Init(const std::string window_name, const int window_width, const int window_height, const int window_x, const int window_y);

	HWND GetWindowHandler() const { return hwnd; }
	bool MousePressed(uint8_t index) const { return mouseButtons[index]; }
	bool IsKeyPressed(char key) const { return keys[key]; }

	int GetMouseX() const { return mouseX; }
	int GetMouseY() const { return mouseY; }

	float GetMouseDeltaX() const { return mouseDeltaX; }
	float GetMouseDeltaY() const { return mouseDeltaY; }

	int GetWidth() const { return width; }
	int GetHeight() const { return height; }

	void LockMouse(bool isLock);
	void UpdateMouseLock();
};