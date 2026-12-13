#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/Animation.hpp"

#include "Game/Chunk.hpp"
#include "Game/WorldGenerator.hpp"
#include "Game/Player.hpp"
#include "Game/Physics.hpp"

#include <thread>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <unordered_set>
#include <string>
#include <span>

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

int width, height;

Player player;

Window win;
Core core;
Renderer renderer;
ChunkList chunkList;
MeshManager meshManager;
PhysicsEngine physicsEngine;
WorldGenerator worldGenerator;
PigSpawner pigSpawner;

GameObject blockIndicator = { "BLOCK_INDICATOR" };

static constexpr float maxClickCooldown = 0.2f;

std::atomic<bool> gameRunning{ true };
bool isLookingAtBlock = false;
float lookingAtBlockTime = 0.0f;
bool blockIndicatorOpacityToggle = false;
static constexpr float lookingAtBlockTimeMax = 0.5f;

float leftClickCooldown = 0.0f;
float rightClickCooldown = 0.0f;

// for fps display
float elapsedTime = 0.0f;
static constexpr float elapsedTimeMax = 0.1f;
unsigned int frameCount = 0;

void CreateBlockSelectIndicator() {
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	Mesh::CreateCube(vertices, indices, 1.001f, Vec3(0.5f));

	meshManager.Add(&core, "BLOCK_INDICATOR", vertices, indices);
	blockIndicator.overlay.a = 0.0f;
}

void MouseClickInput(const float deltaTime) {
	Vec3 origin = player.GetCameraPos();
	Vec3 direction = player.GetLookingDirection();
	Vec3 blockPos, normal;
	std::string bodyName;

	isLookingAtBlock = chunkList.RayCast(origin, direction, PhysicsEngine::MAX_INTERACT_DISTANCE, &blockPos, &normal);

	float maxInteractDistance = (isLookingAtBlock) ? (blockPos - origin).Length() : float(PhysicsEngine::MAX_INTERACT_DISTANCE);
	PhysicsBody* body = physicsEngine.GetBodyRayCast("PLAYER", bodyName, origin, direction, maxInteractDistance);
	
	if (body != nullptr) isLookingAtBlock = false;

	if (isLookingAtBlock) {
		blockIndicator.position = blockPos;
		lookingAtBlockTime += deltaTime;
		float time = std::min({ lookingAtBlockTime / lookingAtBlockTimeMax , 1.0f });

		if (blockIndicatorOpacityToggle) {
			blockIndicator.overlay.a = lerp(0.2f, 0.0f, time);
		} else {
			blockIndicator.overlay.a = lerp(0.0f, 0.2f, time);
		}

		if (time >= 1.0f) {
			blockIndicatorOpacityToggle = !blockIndicatorOpacityToggle;
			lookingAtBlockTime -= lookingAtBlockTimeMax;
		}
	} else {
		blockIndicatorOpacityToggle = false;
		blockIndicator.overlay.a = 0.0f;
		lookingAtBlockTime = 0.0f;
	}

	if (leftClickCooldown >= maxClickCooldown) {
		leftClickCooldown = 0.0f;
	}

	if (rightClickCooldown >= maxClickCooldown) {
		rightClickCooldown = 0.0f;
	}

	bool leftClick = win.MousePressed(0);
	bool rightClick = win.MousePressed(1);

	if (!(leftClick || rightClick)) return;
	
	if (body != nullptr) { // Left Click: Hit Pig
		Pig* pig = pigSpawner.GetPigByBodyName(bodyName);
		if (pig != nullptr) pig->isHit = true;
	}

	if (leftClick) { // Left Click: Break Blocks
		if (leftClickCooldown == 0.0f && isLookingAtBlock) {
			chunkList.BreakBlockAtPosition(&core, &meshManager, blockPos);
		}
		leftClickCooldown += deltaTime;
	} else {
		leftClickCooldown = 0.0f;
	}

	if (rightClick) { // Right Click: Place Blocks
		if (rightClickCooldown == 0.0f && isLookingAtBlock) {
			chunkList.PlaceBlockAtPosition(&core, &meshManager, blockPos, normal);
		}
		rightClickCooldown += deltaTime;
	} else {
		rightClickCooldown = 0.0f;
	}
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PSTR lpCmdLine, _In_ int nCmdShow) {
	win.Init("BlockWorld", 1024, 1024, 0, 0);

	width = win.GetWidth();
	height = win.GetHeight();

	player.Init({ 0.0f, (float)Chunk::GetSurfaceHeight(0, -5), -5.0f }, &physicsEngine);

	core.Init(win.GetWindowHandler(), width, height);

	renderer.Init(&core);
	renderer.CreateSkyBox(&core, &meshManager);
	CreateBlockSelectIndicator();

	physicsEngine.Init(&core);

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 forward(0, 0, 1);
	float yaw = 0, pitch = 0;
	float deltaTime;

	Timer timer;

	win.LockMouse(true);

	pigSpawner.Init(&core, &meshManager, &renderer);
	worldGenerator.Init(&core, &renderer, &meshManager, &chunkList, &player);

	gameRunning = true;
	bool wasDebugKeyPressed = false;

	while (true) {
		win.ProcessMessages();

		if (win.IsKeyPressed(VK_ESCAPE)) break;

		deltaTime = timer.dt();

		elapsedTime += deltaTime;
		frameCount++;

		if (elapsedTime >= elapsedTimeMax) {
			core.UpdateFPS(elapsedTime, frameCount);
			elapsedTime -= elapsedTimeMax;
			frameCount = 0;
		}

		worldGenerator.SpawnPigs(&pigSpawner, &physicsEngine);
		pigSpawner.UpdatePigs(&physicsEngine, &chunkList, player.GetCameraPos(), deltaTime);
		
		yaw += win.GetMouseDeltaX() * mouseSensitivity;
		pitch -= win.GetMouseDeltaY() * mouseSensitivity;

		Matrix rotationX = Matrix::RotateX(-pitch);
		Matrix rotationY = Matrix::RotateY(yaw);

		MouseClickInput(deltaTime);

		player.SetLookingDirection((rotationY * rotationX).MulVec(forward));

		Vec3 moveDir;
		if (win.IsKeyPressed('W')) moveDir.z += 1.0f;
		if (win.IsKeyPressed('S')) moveDir.z -= 1.0f;
		if (win.IsKeyPressed('A')) moveDir.x -= 1.0f;
		if (win.IsKeyPressed('D')) moveDir.x += 1.0f;

		if (win.IsKeyPressed('Q') != wasDebugKeyPressed && win.IsKeyPressed('Q')) {
			core.debugTextShow = !core.debugTextShow;
		}

		wasDebugKeyPressed = win.IsKeyPressed('Q');

		Vec3 lookingDir = player.GetLookingDirection();
		Vec3 forward = Vec3(lookingDir.x, 0.0f, lookingDir.z).Normalize();
		Vec3 right = Vec3(forward.z, 0.0f, -forward.x);

		moveDir = (forward * moveDir.z + right * moveDir.x).Normalize() * Player::MOVE_SPEED;
		player.SetVelocity(&physicsEngine, moveDir);

		if (win.IsKeyPressed(VK_SPACE)) physicsEngine.PhysicsBodyJump(&chunkList, "PLAYER");

		physicsEngine.PhysicsUpdate(&chunkList, deltaTime);
		player.UpdateWorldPosition(&physicsEngine);

		pitch = std::clamp(pitch, -1.5f, 1.5f);

		Matrix view = player.GetViewMatrix();
		Matrix viewProjection = projection * view;

		meshManager.ReleaseAllDeferred(&core);
		meshManager.CreateDeferred(&core);

		core.BeginFrame();

		pigSpawner.DrawPigs(&core, &renderer, &meshManager, viewProjection, deltaTime);
		worldGenerator.DrawChunks(&core, &renderer, &meshManager, viewProjection);
		renderer.DrawShadows(&core, &meshManager, &chunkList, viewProjection, deltaTime);
		renderer.DrawSkyBox(&core, &meshManager, viewProjection, player.GetCameraPos());

		if (isLookingAtBlock) {
			renderer.DrawStatic(&core, &meshManager, std::span(&blockIndicator, 1), viewProjection);
		}

		core.chunkCount = unsigned int(chunkList.chunks.size());

		core.FinishFrame();
	}

	gameRunning = false;
	win.LockMouse(false);

	worldGenerator.WaitForThreads();
	worldGenerator.DeleteDiskChunks();
	core.FlushGraphicsQueue();
	meshManager.ReleaseAll();
	renderer.Release();
	core.Release();
}