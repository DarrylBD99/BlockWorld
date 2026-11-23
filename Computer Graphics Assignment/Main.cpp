#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"

// Forces Application to use NVidia GPU
extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	Window win;
	Core core;


	win.Init("My Window", 1024, 1024, 0, 0);
	core.Init(win.GetWindowHandler(), 1024, 1024);

	while (true) {
		win.ProcessMessages();

		core.BeginFrame();
		if (win.IsKeyPressed(VK_ESCAPE)) {
			break;
		}

		core.FinishFrame();
	}
	core.FlushGraphicsQueue();
}