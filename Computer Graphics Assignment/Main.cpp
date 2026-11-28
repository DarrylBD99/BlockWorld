#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"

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

float mouseSensitivity = 0.002f;

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	Window win;
	win.Init("My Window", 1024, 1024, 0, 0);

	int width = win.GetWidth();
	int height = win.GetHeight();

	Core core;
	core.Init(win.GetWindowHandler(), width, height);

	Renderer renderer;
	renderer.Init(&core);

	MeshManager meshManager;
	Mesh* cube = meshManager.CreateCube(&core);

	std::vector<GameObject> objects = { { cube, Vec3(0, 0, 0) } };

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 cameraPosition(0, 0, -3);
	Vec3 forward(0, 0, 1);
	float yaw = 0, pitch = 0;

	Timer timer;
	float dt;

	//Vec4 lights[4];
	//float time = 0;
	win.LockMouse(true);

	while (true) {
		win.ProcessMessages();

		dt = timer.dt();

		yaw += win.GetMouseDeltaX() * mouseSensitivity;
		pitch -= win.GetMouseDeltaY() * mouseSensitivity;

		Matrix rotationX = Matrix::RotateX(-pitch);
		Matrix rotationY = Matrix::RotateY(yaw);

		Vec3 velocity;
		if (win.IsKeyPressed('W')) velocity.z += 1.0f;
		if (win.IsKeyPressed('S')) velocity.z -= 1.0f;
		if (win.IsKeyPressed('A')) velocity.x -= 1.0f;
		if (win.IsKeyPressed('D')) velocity.x += 1.0f;

		velocity = rotationY.MulVec(velocity.Normalize());

		if (win.IsKeyPressed(VK_SPACE)) velocity.y += 1.0f;
		if (win.IsKeyPressed(VK_SHIFT)) velocity.y -= 1.0f;

		cameraPosition += velocity * dt;

		Vec3 lookingDirection = (rotationY * rotationX).MulVec(forward);

		pitch = std::clamp(pitch, -1.5f, 1.5f);

		Matrix view = Matrix::LookatMatrix(cameraPosition, cameraPosition + lookingDirection, Vec3(0, 1, 0));
		Matrix viewProjection = projection * view;
		
		//time += dt;

		//for (int i = 0; i < 4; i++) {
		//	float angle = time + i * float(std::numbers::pi) / 2.0f;
		//	lights[i] = Vec4(512.0f + cosf(angle) * 307.0f, 512.0f + sinf(angle) * 307.0f, 0, 0);
		//	lights[i] = Vec4(512.0f + cosf(angle) * 307.0f, 512.0f + sinf(angle) * 307.0f, 0, 0);
		//}

		core.BeginFrame();
		if (win.IsKeyPressed(VK_ESCAPE)) {
			break;
		}
		renderer.Draw(&core, objects, viewProjection);
		core.FinishFrame();
	}
	core.FlushGraphicsQueue();
	core.Release();
}