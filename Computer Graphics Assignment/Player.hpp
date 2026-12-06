#pragma once
#include "Boiler/Math.h"
#include "Boiler/Physics.hpp"

#include <string>
#include <utility>

class Player {
private:
	bool definedChunkPos = false;
	int chunkPosX, chunkPosZ;

	std::string physicsBodyName = "PLAYER";


public:
	Vec3 worldPosition;
	Vec3 lookingDirection;

	static constexpr float MOVE_SPEED = 10.0f;
	inline static const Vec3 cameraOffset = Vec3(-0.5f, 1.5f, -0.5f);

	std::pair<int, int> GetPlayerChunkCoord() const {
		return { chunkPosX, chunkPosZ };
	}

	Vec3 GetPlayerChunkPos(const unsigned int chunkSize) const {
		Vec3 chunkPos = worldPosition;
		chunkPos.x -= chunkPosX * (int)chunkSize;
		chunkPos.z -= chunkPosZ * (int)chunkSize;

		return chunkPos;
	}

	void AddVelocity(PhysicsEngine* physicsEngine, Vec3& velocity) {
		PhysicsBody* physicsBody = physicsEngine->GetPhysicsBody(physicsBodyName);		
		
		physicsBody->position += velocity;
		worldPosition = physicsBody->position;
	}

	Matrix GetViewMatrix() {
		Vec3 cameraPos = worldPosition + cameraOffset;

		return Matrix::LookatMatrix(cameraPos, cameraPos + lookingDirection, Vec3(0, 1, 0));
	}

	PhysicsBody* GetPhysicsBody(PhysicsEngine* physicsEngine) const {
		return physicsEngine->GetPhysicsBody(physicsBodyName);
	}

	void UpdateChunkPos(const unsigned int chunkSize) {
		chunkPosX = std::floor(worldPosition.x / chunkSize);
		chunkPosZ = std::floor(worldPosition.z / chunkSize);
	}

	void Init(const Vec3& position, PhysicsEngine* physicsEngine, const unsigned int chunkSize) {
		worldPosition = position;
		UpdateChunkPos(chunkSize);

		physicsEngine->CreatePhysicsBody(physicsBodyName, position, Vec3(0.6f, 2.0f, 0.6f), Vec3(-0.2f, 0.0f, -0.2f));
	}
};