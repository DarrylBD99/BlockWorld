#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Primative.hpp"

// Forces Application to use NVidia GPU
extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

class Timer
{
private:
	LARGE_INTEGER freq;   // Frequency of the performance counter
	LARGE_INTEGER start;  // Starting time

public:
	// Constructor that initializes the frequency
	Timer()
	{
		QueryPerformanceFrequency(&freq);
		reset();
	}

	// Resets the timer
	void reset()
	{
		QueryPerformanceCounter(&start);
	}

	// Returns the elapsed time since the last reset in seconds. Note this should only be called once per frame as it resets the timer.
	float dt()
	{
		LARGE_INTEGER cur;
		QueryPerformanceCounter(&cur);
		float value = static_cast<float>(cur.QuadPart - start.QuadPart) / freq.QuadPart;
		reset();
		return value;
	}
};

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	Window win;
	win.Init("My Window", 1024, 1024, 0, 0);

	Timer timer;

	Core core;
	core.Init(win.GetWindowHandler(), 1024, 1024);
	
	PrimativeRender primRender;
	primRender.Init(&core);

	float dt;

	Vec4 lights[4];
	float time = 0;

	while (true) {
		win.ProcessMessages();

		dt = timer.dt();
		time += dt;

		for (int i = 0; i < 4; i++) {
			float angle = time + i * float(std::numbers::pi) / 2.0f;
			lights[i] = Vec4(512.0f + cosf(angle) * 307.0f, 512.0f + sinf(angle) * 307.0f, 0, 0);
		}

		core.BeginFrame();
		if (win.IsKeyPressed(VK_ESCAPE)) {
			break;
		}
		primRender.Update("time", &time);
		primRender.Update("lights", lights);
		primRender.Draw(&core);

		core.FinishFrame();
	}
	core.FlushGraphicsQueue();
	core.Release();
}