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

struct Pig {
	unsigned int pigID = 0;
	std::string physicsBodyName;
};

class PigSpawner {
private:
	unsigned int nextPigID = 0;

	static constexpr float maxPigDistance = 80.0;

	inline static const Vec3 collisionBoxSize = Vec3(0.9f, 0.9f, 0.9f);
	inline static const Vec3 collisionBoxOffset = Vec3(-0.45f, 0.0f, -0.45f);

	static constexpr std::string_view animations[] = {
		"idle",
		"run forward",
		"hit reaction",
		"turn 90 l",
		"turn 90 r",
	};

	std::vector<Pig> pigs;
	std::vector<AnimatedGameObject> gameObjects;

	AnimationInstance animationInstanceBase;
	std::vector <std::string> textures;
	std::vector <std::string> normalTextures;

	std::queue<Vec3> deferredPigPosition;

public:
	void Init(Core* core, MeshManager* meshManager, Renderer* renderer) {
		GEMLoader::GEMModelLoader modelLoader;

		std::vector<GEMLoader::GEMMesh> pigMeshes;
		GEMLoader::GEMAnimation pigAnimationGEM;
		modelLoader.load("Models/Pig.gem", pigMeshes, pigAnimationGEM);
		std::vector<AnimatedVertex> pigVertices;
		std::vector<unsigned int> pigIndices;
		
		GetMeshData(pigMeshes, pigAnimationGEM, pigVertices, pigIndices, animationInstanceBase, textures, normalTextures);

		meshManager->Add(core, "PIG", pigVertices, pigIndices);
		renderer->LoadTextures(core, textures);
		renderer->LoadTextures(core, normalTextures);
	}

	void CreatePigAtPosition(const float x, const float z, PhysicsEngine* physicsEngine) {
		Pig pig;
		pig.pigID = nextPigID;
		pig.physicsBodyName = "PIG_" + std::to_string(pig.pigID);

		AnimatedGameObject gameObject = { "PIG", {}, 0.01f };
		gameObject.position = { x, float(Chunk::GetSurfaceHeight(x, z)), z };
		float yaw = 0.0f;

		gameObject.textureFilenames = textures;
		gameObject.normalTextureFilenames = normalTextures;
		
		gameObject.animationInstance = animationInstanceBase;
		gameObject.currentAnimation = animations[0];

		if (!physicsEngine->CreatePhysicsBody(pig.physicsBodyName, gameObject.position, collisionBoxSize, collisionBoxOffset)) return;
		pigs.push_back(pig);
		gameObjects.push_back(gameObject);

		nextPigID++;
	}

	void UpdatePigs(PhysicsEngine* physicsEngine, const Vec3& playerPosition, const float& deltaTime) {
		for (unsigned int i = 0; i < pigs.size(); i++) {
			gameObjects[i].visible = (gameObjects[i].position - playerPosition).LengthSquare() < maxPigDistance * maxPigDistance;
			PhysicsBody* body = physicsEngine->GetPhysicsBody(pigs[i].physicsBodyName);
			body->disabled = !gameObjects[i].visible;

			if (!gameObjects[i].visible) continue;
			gameObjects[i].position = body->position;
		}
	}

	void DrawPigs(Core* core, Renderer* renderer, MeshManager* meshManager, const Matrix& viewProjection, const float& deltaTime) {
		renderer->DrawAnimated(core, meshManager, gameObjects, viewProjection, deltaTime);
	}
};