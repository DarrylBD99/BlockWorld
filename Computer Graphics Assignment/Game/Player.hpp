#pragma once
#include "../Boiler/Math.h"
#include "Physics.hpp"

#include <string>

class Player {
private:
	bool definedChunkPos = false;

	std::string physicsBodyName = "PLAYER";

	Vec3 worldPosition;
	Vec3 lookingDirection;

	inline static const Vec3 cameraOffset = Vec3(0.1f, 1.5f, 0.1f);

public:
	static constexpr float MOVE_SPEED = 10.0f;

	Vec3 GetCameraPos() const;
	Vec3 GetLookingDirection() const;
	void SetLookingDirection(const Vec3& lookingDirection_);
	Matrix GetViewMatrix();

	Vec3 GetWorldPosition() const;
	void UpdateWorldPosition(PhysicsEngine* physicsEngine);
	
	void SetVelocity(PhysicsEngine* physicsEngine, const Vec3& velocity);
	void Init(const Vec3& position, PhysicsEngine* physicsEngine);
};