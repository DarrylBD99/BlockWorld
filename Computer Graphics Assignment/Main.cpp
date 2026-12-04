#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/GEMLoader.h"

#include "Chunk.hpp"

#include <thread>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <unordered_set>
#include <string>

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
float moveSpeed = 10.0f;
float dt;

int width, height;

Vec3 playerPosition(0, Chunk::SURFACE_START, -5);
Vec3 lookingDirection;

Window win;
Core core;
Renderer renderer;
MeshManager meshManager;
GEMLoader::GEMModelLoader modelLoader;

int chunkRenderDistance = 12;
std::unordered_set<std::string> chunkGameObjectNames;
std::vector<GameObject> chunkGameObjects;
std::mutex chunkMutex;
std::condition_variable chunkCV;

std::atomic<bool> gameRunning{ true };

void LoadChunks(ChunkGenerator& chunkGenerator) {
	while (gameRunning) {
		std::unique_lock<std::mutex> lock(chunkMutex);
		chunkCV.wait(lock, [&chunkGenerator] { return !chunkGenerator.chunkQueue.empty(); });

		if (!gameRunning) return; // Allows game closing when loop still running

		Chunk* chunk = chunkGenerator.chunkQueue.front();
		chunkGenerator.chunkQueue.pop_front();
		chunkGenerator.queuedChunks.erase(chunk);

		chunk->UpdateMeshData();
		auto it = chunkGameObjectNames.find(chunk->GetMeshData().name);
		if (it == chunkGameObjectNames.end()) {
			chunkGameObjectNames.emplace(chunk->GetMeshData().name);
			chunkGameObjects.push_back(chunk->GetGameObject(&core, &meshManager));
		}
	}
}

void GenerateWorld(ChunkGenerator& chunkGenerator) {
	Vec3 playerChunkPos;
	bool hasPlayerChunk = false;

	while (gameRunning) {
		Vec3 currentPlayerChunkPos;
		currentPlayerChunkPos.x = std::floor(playerPosition.x / Chunk::CHUNK_SIZE);
		currentPlayerChunkPos.y = std::floor(playerPosition.y / Chunk::CHUNK_SIZE);
		currentPlayerChunkPos.z = std::floor(playerPosition.z / Chunk::CHUNK_SIZE);

		if (hasPlayerChunk && playerChunkPos == currentPlayerChunkPos) {
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			continue;
		}
		hasPlayerChunk = true;
		playerChunkPos = currentPlayerChunkPos;

		for (int i = 0; i < chunkRenderDistance; i++) {
			for (int x = (int)playerChunkPos.x - i; x <= (int)playerChunkPos.x + i; x++) {
				for (int z = (int)playerChunkPos.z - i; z <= (int)playerChunkPos.z + i; z++) {
					if (!gameRunning) return; // Allows game closing when loop still running

					if (x * x + z * z > chunkRenderDistance * chunkRenderDistance) continue;

					std::lock_guard<std::mutex> lock(chunkMutex);
					chunkGenerator.GenerateChunk(x, z);
					chunkCV.notify_one();
				}
			}
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
}

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	win.Init("My Window", 1024, 1024, 0, 0);

	width = win.GetWidth();
	height = win.GetHeight();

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
		{ trex, Vec3(0, 4, 0), 0.01f, trexTextures },
		{ acacia, Vec3(-5, 0, 0), 0.02f, acaciaTextures },
	};

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 forward(0, 0, 1);
	float yaw = 0, pitch = 0;

	Timer timer;

	win.LockMouse(true);

	ChunkGenerator chunkGenerator;
	chunkGenerator.Init(&core, &renderer);

	std::thread worldGenThread(GenerateWorld, std::ref(chunkGenerator));
	std::thread chunkCreateThread(LoadChunks, std::ref(chunkGenerator));

	gameRunning = true;
	while (true) {
		win.ProcessMessages();

		if (win.IsKeyPressed(VK_ESCAPE)) break;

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

		playerPosition += velocity * (moveSpeed * dt);
		lookingDirection = (rotationY * rotationX).MulVec(forward);

		pitch = std::clamp(pitch, -1.5f, 1.5f);

		Matrix view = Matrix::LookatMatrix(playerPosition, playerPosition + lookingDirection, Vec3(0, 1, 0));
		Matrix viewProjection = projection * view;
		
		//time += dt;

		//for (int i = 0; i < 4; i++) {
		//	float angle = time + i * float(std::numbers::pi) / 2.0f;
		//	lights[i] = Vec4(512.0f + cosf(angle) * 307.0f, 512.0f + sinf(angle) * 307.0f, 0, 0);
		//	lights[i] = Vec4(512.0f + cosf(angle) * 307.0f, 512.0f + sinf(angle) * 307.0f, 0, 0);
		//}
		core.BeginFrame();

		// Render Objects
		renderer.Draw(&core, objects, viewProjection);
		renderer.Draw(&core, chunkGameObjects, viewProjection);

		core.FinishFrame();
	}

	gameRunning = false;
	win.LockMouse(false);

	worldGenThread.join();
	chunkCreateThread.join();
	core.FlushGraphicsQueue();
	core.Release();
}