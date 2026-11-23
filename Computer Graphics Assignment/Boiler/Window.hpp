#pragma once

#define WIN32_LEAN_AND_MEAN
#define WINDOW_GET_X_LPARAM( lp ) (( int )( short ) LOWORD( lp ))
#define WINDOW_GET_Y_LPARAM( lp ) (( int )( short ) HIWORD( lp ))

#include <Windows.h>
#include <string>

class Window {
private:
	bool keys[256];
	int mouseX;
	int mouseY;
	bool mouseButtons[3];

	HWND hwnd;
	HINSTANCE hinstance;

	int width, height;

	std::string name;

public:
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	
	void UpdateMouse(const int mouseX_, const int mouseY_);
	void ProcessMessages();
	void Create(const std::string window_name, const int window_width, const int window_height, const int window_x, const int window_y);
};