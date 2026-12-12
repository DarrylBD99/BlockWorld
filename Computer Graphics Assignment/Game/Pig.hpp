#pragma once

#include "../Boiler/GEMLoader.h"
#include "../Boiler/GEMImport.hpp"
#include "../Boiler/Core.hpp"
#include "../Boiler/Mesh.hpp"
#include "../Boiler/Renderer.hpp"

#include "Chunk.hpp"
#include "Physics.hpp"

#include <vector>
#include <string>
#include <unordered_map>

enum PigState {
	Still = 0,
	Wander = 1,
	Hit = 2,
	Scared = 3
};

class PigAnimationManager {
private:
	static constexpr unsigned int animationCount = 5;

	static constexpr std::string_view animations[animationCount] = {
		"idle",
		"run forward",
		"hit reaction",
		"turn 90 l",
		"turn 90 r",
	};

	inline static std::vector<float> animationDurations = std::vector<float>(animationCount);

	float time = 0.0f;
	unsigned int animationIndex = 0;

public:
	static float GetHitDuration();
	static void InitAnimations(Animation* animation);

	// Unused: Rotation Animations
	//void SetRotationAnimation(const float yawOld, const float yawNew);

	std::string GetCurrentAnimation() const;
	void ChangeAnimation(const unsigned int newIndex);
	void SetAnimationBasedOnState(const PigState& state);
	void SyncAnimation(AnimatedGameObject& gameObject) const;
	void Update(const float& deltaTime);
};

struct Pig {
	unsigned int pigID = 0;
	std::string physicsBodyName;
	PigAnimationManager animationManager;

	PigState state;
	float stateCounter = 0.0f;
	float stateCounterMax = 0.0f;

	bool isHit = false;
};

class PigSpawner {
private:
	unsigned int nextPigID = 0;

	static constexpr float maxPigDistance = 80.0;

	inline static const Vec3 collisionBoxSize = Vec3(0.9f, 0.9f, 0.9f);
	inline static const Vec3 collisionBoxOffset = Vec3(-0.45f, 0.0f, -0.45f);

	std::vector<Pig> pigs;
	std::vector<AnimatedGameObject> gameObjects;

	AnimationInstance animationInstanceBase;
	std::vector <std::string> textures;
	std::vector <std::string> normalTextures;

	std::queue<Vec3> deferredPigPosition;

public:
	float GetRandomStateCounter(Pig& pig, const Vec3& position) const;
	float GetRandomYaw(Pig& pig, const Vec3& position) const;
	
	void MovePig(const Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, ChunkList* chunkList, const float& speed) const;
	Pig* GetPigByBodyName(const std::string bodyName);
	void HitPig(Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, const Vec3& playerPos);

	void Init(Core* core, MeshManager* meshManager, Renderer* renderer);
	void CreatePigAtPosition(const float x, const float z, PhysicsEngine* physicsEngine);

	void ChangeStatesOnTime(Pig& pig, AnimatedGameObject& gameObject, const Vec3& playerPos, const float& deltaTime) const;
	void PigStateAction(Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, ChunkList* chunkList, const float& deltaTime) const;

	void UpdatePigs(PhysicsEngine* physicsEngine, ChunkList* chunkList, const Vec3& playerPos, const float& deltaTime);
	void DrawPigs(Core* core, Renderer* renderer, MeshManager* meshManager, const Matrix& viewProjection, const float& deltaTime);
};