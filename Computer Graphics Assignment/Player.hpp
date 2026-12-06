#pragma once
#include "Boiler/Math.h"
#include "Boiler/Physics.hpp"

#include <string>

class Player {
private:
	bool definedChunkPos = false;

	std::string physicsBodyName = "PLAYER";

	Vec3 worldPosition;
	Vec3 lookingDirection;

	inline static const Vec3 cameraOffset = Vec3(-0.5f, 1.5f, -0.5f);

public:

	static constexpr float MOVE_SPEED = 10.0f;

	Vec3 GetCameraPos() const {
		return worldPosition + cameraOffset;
	}

	Vec3 GetLookingDirection() const {
		return lookingDirection;
	}

	void SetLookingDirection(const Vec3& lookingDirection_) {
		lookingDirection = lookingDirection_;
	}

	Vec3 GetWorldPosition() const {
		return worldPosition;
	}

	void AddVelocity(PhysicsEngine* physicsEngine, Vec3& velocity) {
		PhysicsBody* physicsBody = physicsEngine->GetPhysicsBody(physicsBodyName);		
		
		physicsBody->position += velocity;
		UpdateWorldPosition(physicsEngine);
	}

	void UpdateWorldPosition(PhysicsEngine* physicsEngine) {
		worldPosition = physicsEngine->GetPosition(physicsBodyName);
	}

	Matrix GetViewMatrix() {
		Vec3 cameraPos = GetCameraPos();

		return Matrix::LookatMatrix(cameraPos, cameraPos + lookingDirection, Vec3(0, 1, 0));
	}

	PhysicsBody* GetPhysicsBody(PhysicsEngine* physicsEngine) const {
		return physicsEngine->GetPhysicsBody(physicsBodyName);
	}

	void Init(const Vec3& position, PhysicsEngine* physicsEngine, const unsigned int chunkSize) {
		worldPosition = position;

		physicsEngine->CreatePhysicsBody(physicsBodyName, position, Vec3(0.6f, 2.0f, 0.6f), Vec3(-0.2f, 0.0f, -0.2f));
	}
};