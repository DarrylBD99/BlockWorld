#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/GEMLoader.h"

#include "Chunk.hpp"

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
	GEMLoader::GEMModelLoader modelLoader;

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

	// Chunk Test
	Chunk chunk;

	unsigned int innerCube = 5;
	for (unsigned int z = 0; z < chunk.CHUNK_SIZE; z++)
		for (unsigned int y = 0; y < chunk.CHUNK_SIZE; y++)
			for (unsigned int x = 0; x < chunk.CHUNK_SIZE; x++) {
				if (x <= 0 || (x + 1) >= chunk.CHUNK_SIZE ||
					y <= 0 || (y + 1) >= chunk.CHUNK_SIZE ||
					z <= 0 || (z + 1) >= chunk.CHUNK_SIZE)

					chunk.SetBlock(x, y, z, BlockType::Temp);

				else if (x >= innerCube && x < chunk.CHUNK_SIZE - innerCube &&
						 y >= innerCube && y < chunk.CHUNK_SIZE - innerCube &&
						 z >= innerCube && z < chunk.CHUNK_SIZE - innerCube)

					chunk.SetBlock(x, y, z, BlockType::Dirt);
			}

	//for (unsigned int i = 0; i < chunk.DATA_SIZE; i++) {
	//	chunk.SetBlock(i, BlockType::Temp);
	//}

	renderer.LoadTextures(&core, Chunk::TextureList);
	objects.push_back(chunk.CreateGameObject(&core, &meshManager));

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 cameraPosition(0, 0, -5);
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

		cameraPosition += velocity * (moveSpeed * dt);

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