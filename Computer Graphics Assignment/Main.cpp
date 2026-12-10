#include "Boiler/Window.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/GEMLoader.h"
#include "Boiler/Animation.hpp"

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

static void GetMeshData(const std::vector<GEMLoader::GEMMesh>& meshes, const GEMLoader::GEMAnimation& gemAnimation, std::vector<AnimatedVertex>& vertices, std::vector<unsigned int>& indices, AnimationInstance& animationInstance, std::vector <std::string>& textureFilenames, std::vector <std::string>& normalTextureFilenames) {
	for (GEMLoader::GEMMesh mesh : meshes) {
		unsigned int indexBase = (unsigned int)vertices.size();

		for (unsigned int i = 0; i < mesh.verticesAnimated.size(); i++) {
			AnimatedVertex vertex;
			memcpy(&vertex, &mesh.verticesAnimated[i], sizeof(GEMLoader::GEMAnimatedVertex));
			vertex.textureIndex = 0;

			vertices.push_back(vertex);
		}

		for (unsigned int index : mesh.indices) {
			indices.push_back(indexBase + index);
		}

		textureFilenames.push_back(mesh.material.find("albedo").getValue());
		normalTextureFilenames.push_back(mesh.material.find("nh").getValue());
	}

	animationInstance.Init();
	Animation* animation = animationInstance.GetAnimation();

	for (GEMLoader::GEMBone gemBone : gemAnimation.bones){
		Bone bone;
		bone.name = gemBone.name;
		memcpy(&bone.offset, &gemBone.offset, 16 * sizeof(float));
		bone.parentIndex = gemBone.parentIndex;
		animation->AddBone(bone);
	}

	for (GEMLoader::GEMAnimationSequence animSequence : gemAnimation.animations) {
		std::string name = animSequence.name;
		AnimationSequence aseq;
		aseq.SetTicksPerSecond(animSequence.ticksPerSecond);

		for (GEMLoader::GEMAnimationFrame& gemFrame : animSequence.frames) {
			AnimationFrame animationFrame;
			for (int index = 0; index < gemFrame.positions.size(); index++) {
				Vec3 p;
				Quaternion q;
				Vec3 s;
				memcpy(&p, &gemFrame.positions[index], sizeof(Vec3));
				animationFrame.positions.push_back(p);
				memcpy(&q, &gemFrame.rotations[index], sizeof(Quaternion));
				animationFrame.rotations.push_back(q);
				memcpy(&s, &gemFrame.scales[index], sizeof(Vec3));
				animationFrame.scales.push_back(s);
			}
			aseq.AddFrame(animationFrame);
		}

		animation->AddAnimationSequence(name, aseq);
	}
}

static void GetMeshData(const std::vector<GEMLoader::GEMMesh> meshes, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, std::vector <std::string>& textureFilenames, std::vector <std::string>& normalTextureFilenames) {
	for (GEMLoader::GEMMesh mesh : meshes) {
		unsigned int indexBase = (unsigned int)vertices.size();

		for (unsigned int i = 0; i < mesh.verticesStatic.size(); i++) {
			Vertex vertex;
			memcpy(&vertex, &mesh.verticesStatic[i], sizeof(GEMLoader::GEMStaticVertex));
			vertex.textureIndex = 0;

			vertices.push_back(vertex);

		}

		for (unsigned int index : mesh.indices) {
			indices.push_back(indexBase + index);
		}

		textureFilenames.push_back(mesh.material.find("albedo").getValue());
		normalTextureFilenames.push_back(mesh.material.find("nh").getValue());
	}
}

float mouseSensitivity = 0.002f;

int width, height;

Player player;

Window win;
Core core;
Renderer renderer;
MeshManager meshManager;
PhysicsEngine physicsEngine;
ChunkGenerator chunkGenerator;

GEMLoader::GEMModelLoader modelLoader;

static constexpr float gravity = -24.0f;
static constexpr float jumpForce = 8.4f;
static constexpr float fallMultiplier = 1.0f;
static constexpr float maxFall = -18.0f;

static constexpr float maxClickCooldown = 0.2f;

std::atomic<bool> gameRunning{ true };

static constexpr float physicsDeltaTime = 1.0f / 60.0f;
float dtCounter = 0.0f;
float gravityCount = 0.0f;
void PhysicsUpdate(const float& deltaTime) {
	dtCounter += deltaTime;
	if (dtCounter < physicsDeltaTime) return;

	dtCounter -= physicsDeltaTime;

	Vec3 velocity;
	if (win.IsKeyPressed('W')) velocity.z += 1.0f;
	if (win.IsKeyPressed('S')) velocity.z -= 1.0f;
	if (win.IsKeyPressed('A')) velocity.x -= 1.0f;
	if (win.IsKeyPressed('D')) velocity.x += 1.0f;

	Vec3 lookingDir = player.GetLookingDirection();
	Vec3 forward = Vec3(lookingDir.x, 0.0f, lookingDir.z).Normalize();
	Vec3 right = Vec3(forward.z, 0.0f, -forward.x);

	velocity = (forward * velocity.z + right * velocity.x).Normalize() * Player::MOVE_SPEED * physicsDeltaTime;

	gravityCount += gravity * physicsDeltaTime;
	gravityCount = std::max(gravityCount, maxFall);

	bool falling = gravityCount <= 0.0f;
	PhysicsBody* playerPhysicsBody = player.GetPhysicsBody(&physicsEngine);
	bool grounded = falling && chunkGenerator.IsColliding(&physicsEngine, player.GetWorldPosition(), playerPhysicsBody, Vec3(0.0f, gravityCount * physicsDeltaTime, 0.0f));

	if (grounded) {
		gravityCount = 0.0f;

		if (win.IsKeyPressed(VK_SPACE)) gravityCount = jumpForce;
	}
	// Tried adding a curve where falling is faster than jumping similar to platformers
	// Didn't like how it felt
	//else if (falling && gravityCount > maxFall) {
	//	gravityCount *= fallMultiplier;
	//}

	velocity.y = gravityCount * physicsDeltaTime;

	chunkGenerator.UpdateCollision(&physicsEngine, player.GetWorldPosition(), playerPhysicsBody, velocity);

	// Makes sure that player doesn't fall face in the earth when chunk has not loaded
	if (chunkGenerator.GetChunk(chunkGenerator.GetChunkCoord(player.GetWorldPosition())) != nullptr) {
		player.AddVelocity(&physicsEngine, velocity);
	} else {
		gravityCount = 0.0f;
	}
}

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow) {
	win.Init("BlockWorld", 1024, 1024, 0, 0);

	width = win.GetWidth();
	height = win.GetHeight();

	player.Init({ 0.0f, (float)Chunk::GetSurfaceHeight(0, -5), -5.0f }, &physicsEngine, Chunk::CHUNK_SIZE);

	core.Init(win.GetWindowHandler(), width, height);

	renderer.Init(&core);
	renderer.CreateSkyBox(&core, &meshManager);

	// Pig
	std::vector<GEMLoader::GEMMesh> pigMeshes;
	GEMLoader::GEMAnimation pigAnimationGEM;
	modelLoader.load("Models/Pig.gem", pigMeshes, pigAnimationGEM);
	std::vector<AnimatedVertex> pigVertices;
	std::vector<unsigned int> pigIndices;
	AnimationInstance pigAnimation;
	std::vector <std::string> pigTextures;
	std::vector <std::string> pigNormalTextures;

	GetMeshData(pigMeshes, pigAnimationGEM, pigVertices, pigIndices, pigAnimation, pigTextures, pigNormalTextures);

	Mesh* pig = meshManager.Add(&core, "PIG", pigVertices, pigIndices);
	renderer.LoadTextures(&core, pigTextures);
	renderer.LoadTextures(&core, pigNormalTextures);

	std::vector<AnimatedGameObject> animatedObjects = {
		{ "PIG", Vec3(0, (float)Chunk::GetSurfaceHeight(0, 0), 0), 0.01f, pigTextures, pigNormalTextures, pigAnimation, "run forward"},
	};

	Matrix projection = Matrix::ProjectionMatrix(60.0f, float(width), float(height), 0.1f, 1000.0f);
	Vec3 forward(0, 0, 1);
	float yaw = 0, pitch = 0;
	float deltaTime;

	Timer timer;

	win.LockMouse(true);

	chunkGenerator.Init(&core, &renderer, &meshManager, &player);

	gameRunning = true;

	float leftClickCooldown = 0.0f;
	float rightClickCooldown = 0.0f;

	while (true) {
		win.ProcessMessages();

		if (win.IsKeyPressed(VK_ESCAPE)) break;

		deltaTime = timer.dt();

		yaw += win.GetMouseDeltaX() * mouseSensitivity;
		pitch -= win.GetMouseDeltaY() * mouseSensitivity;

		Matrix rotationX = Matrix::RotateX(-pitch);
		Matrix rotationY = Matrix::RotateY(yaw);

		if (leftClickCooldown >= maxClickCooldown) {
			leftClickCooldown = 0.0f;
		}
		if (rightClickCooldown >= maxClickCooldown) {
			rightClickCooldown = 0.0f;
		}

		if (win.MousePressed(0)) { // Left Click: Break Blocks
			if (leftClickCooldown == 0.0f) {
				chunkGenerator.BreakBlock(&core, &meshManager, player.GetCameraPos(), player.GetLookingDirection());
			}
			leftClickCooldown += deltaTime;
		} else {
			leftClickCooldown = 0.0f;
		}

		if (win.MousePressed(1)) { // Right Click: Place Blocks
			if (rightClickCooldown == 0.0f) {
				chunkGenerator.PlaceBlock(&core, &meshManager, player.GetCameraPos(), player.GetLookingDirection());
			}
			rightClickCooldown += deltaTime;
		} else {
			rightClickCooldown = 0.0f;
		}

		player.SetLookingDirection((rotationY * rotationX).MulVec(forward));

		PhysicsUpdate(deltaTime);

		pitch = std::clamp(pitch, -1.5f, 1.5f);

		Matrix view = player.GetViewMatrix();
		Matrix viewProjection = projection * view;

		meshManager.ReleaseAllDeferred(&core);
		meshManager.CreateDeferred(&core);

		core.BeginFrame();

		renderer.DrawAnimated(&core, &meshManager, animatedObjects, viewProjection, deltaTime);
		renderer.DrawSkyBox(&core, &meshManager, viewProjection, player.GetCameraPos());
		chunkGenerator.DrawChunks(&core, &renderer, &meshManager, viewProjection);

		core.FinishFrame();
	}

	gameRunning = false;
	win.LockMouse(false);

	chunkGenerator.WaitForThreads();
	core.FlushGraphicsQueue();
	meshManager.ReleaseAll();
	renderer.Release();
	core.Release();
}