#pragma once

#include "Boiler/GEMLoader.h"
#include "Boiler/GEMImport.hpp"
#include "Boiler/Core.hpp"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"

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
	static float GetHitDuration() {
		return animationDurations[2];
	}

	static void InitAnimations(Animation* animation) {
		for (unsigned int i = 0; i < animationCount; i++) {
			animationDurations[i] = animation->GetAnimationSequence(std::string{animations[i]}).Duration();
		}
	}

	std::string GetCurrentAnimation() const {
		return std::string { animations[animationIndex] };
	}

	void ChangeAnimation(const unsigned int newIndex) {
		animationIndex = newIndex;
		time = 0.0f;
	}

	// Unused: Rotation Animations
	void SetRotationAnimation(const float yawOld, const float yawNew) {
		float difference = yawNew - yawOld;

		// Convert from [0, 2PI] to [-PI, +PI]
		difference = fmodf(difference + float(M_PI), 2.0f * float(M_PI));
		difference = (difference >= 0.0f) ? (difference - float(M_PI)) : (difference + float(M_PI));

		// Don't Play Animation if rotation is very small
		if (std::abs(difference) < 0.1f) return;
		ChangeAnimation((difference > 0.0f) ? 4 : 3);
	}

	void SetAnimationBasedOnState(const PigState& state) {
		switch (state)
		{
		case PigState::Still: {
			ChangeAnimation(0);
			break;
		}
		case PigState::Wander:
		case PigState::Scared: {
			ChangeAnimation(1);
			break;
		}
		case PigState::Hit: {
			ChangeAnimation(2);
			break;
		}
		default:
			break;
		}
	}

	void SyncAnimation(AnimatedGameObject& gameObject) const {
		gameObject.currentAnimation = animations[animationIndex];
	}

	void Update(const float& deltaTime) {
		time += deltaTime;
		if (time < animationDurations[animationIndex]) return;
		time = 0;

		if (animationIndex == 3 || animationIndex == 4)
			ChangeAnimation(1);
	}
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
	float GetRandomStateCounter(Pig& pig, const Vec3& position) const {
		std::seed_seq seed{ int(pig.pigID), int(position.x), int(position.y), int(position.z) };
		std::mt19937 rng(seed);

		return std::uniform_real_distribution<float>(2.0f, 5.0f)(rng);
	}

	float GetRandomYaw(Pig& pig, const Vec3& position) const {
		std::seed_seq seed{ int(pig.pigID), int(position.x), int(position.y), int(position.z) };
		std::mt19937 rng(seed);

		return std::uniform_real_distribution<float>(0.0f, 2.0f * float(M_PI))(rng);
	}

	void MovePig(const Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, ChunkList* chunkList, const float& speed) const {
		Vec3 forward = Vec3(sinf(gameObject.yaw), 0.0f, cosf(gameObject.yaw)).Normalize();
		if (physicsEngine->IsCollidingBlocks(chunkList, physicsEngine->GetPhysicsBody(pig.physicsBodyName), forward * 0.2f)) {
			physicsEngine->PhysicsBodyJump(chunkList, pig.physicsBodyName);
		}

		physicsEngine->SetMovementVelocity(pig.physicsBodyName, forward * speed);
	}

	Pig* GetPigByBodyName(const std::string bodyName) {
		for (Pig& entry : pigs) {
			if (entry.physicsBodyName == bodyName) return &entry;
		}

		return nullptr;
	}

	void HitPig(Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, const Vec3& playerPos) {
		if (!pig.isHit) return;
		pig.isHit = false;
		
		if (pig.state == PigState::Hit) return;
		pig.state = PigState::Hit;
		pig.stateCounter = 0.0f;
		pig.stateCounterMax = PigAnimationManager::GetHitDuration();
		pig.animationManager.SetAnimationBasedOnState(PigState::Hit);

		// Knockback
		Vec3 direction = gameObject.position - playerPos;
		Vec3 knockback = Vec3(direction.x, 0.0f, direction.z).Normalize() * 6.0f;
		knockback.y = 5.0f;

		PhysicsBody* body = physicsEngine->GetPhysicsBody(pig.physicsBodyName);
		if (body != nullptr) body->velocity = knockback;

		gameObject.overlay = { 2.0f, 0.0f, 0.0f };
	}

	void Init(Core* core, MeshManager* meshManager, Renderer* renderer) {
		GEMLoader::GEMModelLoader modelLoader;

		std::vector<GEMLoader::GEMMesh> pigMeshes;
		GEMLoader::GEMAnimation pigAnimationGEM;
		modelLoader.load("Models/Pig.gem", pigMeshes, pigAnimationGEM);
		std::vector<AnimatedVertex> pigVertices;
		std::vector<unsigned int> pigIndices;

		GetMeshData(pigMeshes, pigAnimationGEM, pigVertices, pigIndices, animationInstanceBase, textures, normalTextures);


		PigAnimationManager::InitAnimations(animationInstanceBase.GetAnimation());
		meshManager->Add(core, "PIG", pigVertices, pigIndices);
		renderer->LoadTextures(core, textures);
		renderer->LoadTextures(core, normalTextures);
	}

	void CreatePigAtPosition(const float x, const float z, PhysicsEngine* physicsEngine) {
		Pig pig;
		pig.pigID = nextPigID;
		pig.physicsBodyName = "PIG_" + std::to_string(pig.pigID);
		pig.state = PigState::Still;

		AnimatedGameObject gameObject = { "PIG", {}, 0.01f };
		gameObject.position = { x, float(Chunk::GetSurfaceHeight(x, z)), z };
		float yaw = GetRandomYaw(pig, gameObject.position);

		gameObject.textureFilenames = textures;
		gameObject.normalTextureFilenames = normalTextures;
		
		gameObject.animationInstance = animationInstanceBase;

		pig.stateCounterMax = GetRandomStateCounter(pig, gameObject.position);

		if (!physicsEngine->CreatePhysicsBody(pig.physicsBodyName, gameObject.position, collisionBoxSize, collisionBoxOffset)) return;
		pigs.push_back(pig);
		gameObjects.push_back(gameObject);

		nextPigID++;
	}

	void ChangeStatesOnTime(Pig& pig, AnimatedGameObject& gameObject, const Vec3& playerPos, const float& deltaTime) const {
		if (pig.state == PigState::Hit && gameObject.animationInstance.AnimationFinished()) {
			pig.state = PigState::Scared;
			pig.animationManager.SetAnimationBasedOnState(PigState::Scared);
			pig.stateCounterMax = GetRandomStateCounter(pig, gameObject.position);
			return;
		}
		
		pig.stateCounter += deltaTime;
		if (pig.stateCounter < pig.stateCounterMax) return;
		pig.stateCounter -= pig.stateCounterMax;

		switch (pig.state)
		{
			case PigState::Still: {
				pig.state = PigState::Wander; // Transition to Wander: Face at a random direction
				gameObject.yaw = GetRandomYaw(pig, gameObject.position);
				break;
			}
			case PigState::Wander: { // Transition to Still
				pig.state = PigState::Still;
				break;
			}
			case PigState::Scared: { // Transition to Still
				pig.state = PigState::Still;
				break;
			}
			case PigState::Hit: { // Transition to Scared: Face away from player and reset hit color
				pig.state = PigState::Scared;
				gameObject.overlay = { 1.0f };

				Vec3 direction = gameObject.position - playerPos;
				gameObject.yaw = atan2f(direction.x, direction.z);
				break;
			}
		}

		pig.animationManager.SetAnimationBasedOnState(pig.state);
		pig.stateCounterMax = GetRandomStateCounter(pig, gameObject.position);
	}

	void PigStateAction(Pig& pig, AnimatedGameObject& gameObject, PhysicsEngine* physicsEngine, ChunkList* chunkList, const float& deltaTime) const {
		pig.animationManager.Update(deltaTime);

		switch (pig.state)
		{
		case PigState::Still: {
			physicsEngine->SetMovementVelocity(pig.physicsBodyName, { 0.0f });
			break;
		}
		case PigState::Hit: {
			physicsEngine->SetMovementVelocity(pig.physicsBodyName, { 0.0f });
			break;
		}
		case PigState::Wander: {
			MovePig(pig, gameObject, physicsEngine, chunkList, 3.0f);
			break;
		}
		case PigState::Scared: {
			MovePig(pig, gameObject, physicsEngine, chunkList, 5.0f);
			break;
		}
		}
	}

	void UpdatePigs(PhysicsEngine* physicsEngine, ChunkList* chunkList, const Vec3& playerPos, const float& deltaTime) {
		for (unsigned int i = 0; i < pigs.size(); i++) {
			Pig& pig = pigs[i];
			AnimatedGameObject& gameObject = gameObjects[i];

			gameObject.visible = (gameObject.position - playerPos).LengthSquare() < maxPigDistance * maxPigDistance;
			PhysicsBody* body = physicsEngine->GetPhysicsBody(pig.physicsBodyName);
			body->disabled = !gameObject.visible;

			if (!gameObject.visible) continue;
			gameObject.position = body->position;

			HitPig(pig, gameObject, physicsEngine, playerPos);
			ChangeStatesOnTime(pig, gameObject, playerPos, deltaTime);
			PigStateAction(pig, gameObject, physicsEngine, chunkList, deltaTime);
			pig.animationManager.SyncAnimation(gameObject);
		}
	}

	void DrawPigs(Core* core, Renderer* renderer, MeshManager* meshManager, const Matrix& viewProjection, const float& deltaTime) {
		renderer->DrawAnimated(core, meshManager, gameObjects, viewProjection, deltaTime);
	}
};