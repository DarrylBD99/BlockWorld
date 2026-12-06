#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/GEMLoader.h"

#include "Chunk.hpp"
#include "Player.hpp"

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

void GetMeshData(const std::vector<GEMLoader::GEMMesh> meshes, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, std::vector <std::string>& textureFilenames) {
	for (GEMLoader::GEMMesh mesh : meshes) {
		unsigned int indexBase = (unsigned int)vertices.size();

		if (mesh.isAnimated()) {
			for (GEMLoader::GEMAnimatedVertex animatedVertex : mesh.verticesAnimated) {
				Vertex vertex;
				memcpy(&vertex, &animatedVertex, sizeof(Vertex));
				vertex.textureIndex = 0;
				
				vertices.push_back(vertex);
			}
		}
		else {
			for (GEMLoader::GEMStaticVertex staticVertex : mesh.verticesStatic) {
				Vertex vertex;
				memcpy(&vertex, &staticVertex, sizeof(Vertex));
				vertex.textureIndex = 0;

				vertices.push_back(vertex);

			}
		}

		for (unsigned int index : mesh.indices) {
			indices.push_back(indexBase + index);
		}

		textureFilenames.push_back(mesh.material.find("albedo").getValue());
	}
}

float mouseSensitivity = 0.002f;
float dt;

int width, height;

Player player;

Window win;
Core core;
Renderer renderer;
MeshManager meshManager;
PhysicsEngine physicsEngine;

GEMLoader::GEMModelLoader modelLoader;

static constexpr float gravity = -24.0f;
static constexpr float jumpForce = 8.4f;
static constexpr float fallMultiplier = 1.0f;
static constexpr float maxFall = -18.0f;

std::atomic<bool> gameRunning{ true };

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	win.Init("My Window", 1024, 1024, 0, 0);

	width = win.GetWidth();
	height = win.GetHeight();

	player.Init({ 0.0f, (float)Chunk::GetSurfaceHeight(0, -5), -5.0f }, &physicsEngine, Chunk::CHUNK_SIZE);
	PhysicsBody* playerPhysicsBody = player.GetPhysicsBody(&physicsEngine);

	core.Init(win.GetWindowHandler(), width, height);

	renderer.Init(&core);

	// Trex
	std::vector<GEMLoader::GEMMesh> trexMeshes;
	modelLoader.load("Models/TRex.gem", trexMeshes);
	std::vector<Vertex> trexVertices;
	std::vector<unsigned int> trexIndices;
	std::vector <std::string> trexTextures;
	GetMeshData(trexMeshes, trexVertices, trexIndices, trexTextures);
	Mesh* trex = meshManager.Add(&core, "TREX", trexVertices, trexIndices);
	renderer.LoadTextures(&core, trexTextures);

	// Acacia
	std::vector<GEMLoader::GEMMesh> acaciaMeshes;
	modelLoader.load("Models/acacia_003.gem", acaciaMeshes);
	std::vector<Vertex> acaciaVertices;
	std::vector<unsigned int> acaciaIndices;
	std::vector <std::string> acaciaTextures;
	GetMeshData(acaciaMeshes, acaciaVertices, acaciaIndices, acaciaTextures);
	Mesh* acacia = meshManager.Add(&core, "ACACIA", acaciaVertices, acaciaIndices);
	renderer.LoadTextures(&core, acaciaTextures);

	std::vector<GameObject> objects = {
		{ "TREX", Vec3(0, 4, 0), 0.01f, trexTextures },
		{ "ACACIA", Vec3(-5, 0, 0), 0.02f, acaciaTextures },
	};

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 forward(0, 0, 1);
	float yaw = 0, pitch = 0;

	Timer timer;

	win.LockMouse(true);

	ChunkGenerator chunkGenerator;
	chunkGenerator.Init(&core, &renderer, &meshManager, &player);

	float gravityCount = 0.0f;

	gameRunning = true;
	while (true) {
		win.ProcessMessages();

		if (win.IsKeyPressed(VK_ESCAPE)) break;

		dt = timer.dt();

		yaw += win.GetMouseDeltaX() * mouseSensitivity;
		pitch -= win.GetMouseDeltaY() * mouseSensitivity;

		Matrix rotationX = Matrix::RotateX(-pitch);
		Matrix rotationY = Matrix::RotateY(yaw);

		if (win.MousePressed(0)) { // Left Click: Break Blocks
			chunkGenerator.BreakBlock(&core, &meshManager, player.GetCameraPos(), player.GetLookingDirection());
		}

		Vec3 velocity;
		if (win.IsKeyPressed('W')) velocity.z += 1.0f;
		if (win.IsKeyPressed('S')) velocity.z -= 1.0f;
		if (win.IsKeyPressed('A')) velocity.x -= 1.0f;
		if (win.IsKeyPressed('D')) velocity.x += 1.0f;

		velocity = rotationY.MulVec(velocity.Normalize()) * Player::MOVE_SPEED * dt;

		gravityCount += gravity * dt;
		gravityCount = std::max(gravityCount, maxFall);

		bool falling = gravityCount <= 0.0f;
		bool grounded = falling && chunkGenerator.IsColliding(&physicsEngine, player.GetWorldPosition(), playerPhysicsBody, Vec3(0.0f, gravityCount * dt, 0.0f));

		if (grounded) {
			gravityCount = 0.0f;

			if (win.IsKeyPressed(VK_SPACE)) gravityCount = jumpForce;
		}
		// Tried adding a curve where falling is faster than jumping similar to platformers
		// Didn't like how it felt
		//else if (falling && gravityCount > maxFall) {
		//	gravityCount *= fallMultiplier;
		//}

		velocity.y = gravityCount * dt;

		chunkGenerator.UpdateCollision(&physicsEngine, player.GetWorldPosition(), playerPhysicsBody, velocity);

		// Makes sure that player doesn't fall face in the earth when chunk has not loaded
		if (chunkGenerator.GetChunk(chunkGenerator.GetChunkCoord(player.GetWorldPosition())) != nullptr) {
			player.AddVelocity(&physicsEngine, velocity);
		}

		player.SetLookingDirection((rotationY * rotationX).MulVec(forward));

		pitch = std::clamp(pitch, -1.5f, 1.5f);

		Matrix view = player.GetViewMatrix();
		Matrix viewProjection = projection * view;

		meshManager.CreateDeferred(&core);

		core.BeginFrame();

		renderer.Draw(&core, &meshManager, objects, viewProjection);
		chunkGenerator.DrawChunks(&core, &renderer, &meshManager, viewProjection);

		core.FinishFrame();
	}

	gameRunning = false;
	win.LockMouse(false);

	chunkGenerator.WaitForThreads();
	core.FlushGraphicsQueue();
	core.Release();
}