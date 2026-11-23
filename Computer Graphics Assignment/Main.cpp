#include "Window.hpp"

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	Window win;
	win.Create("My Window", 1024, 1024, 0, 0);
	while (true) {
		win.ProcessMessages();
	}
}