#pragma once

#include <algorithm>
#include <cmath>
#include <queue>
#include <string>
#include <unordered_map>

#include "../Boiler/Math.h"
#include "../Boiler/Core.hpp"
#include "CollisionBox.hpp"
#include "Chunk.hpp"

struct PhysicsBody {
	Vec3 position = {};
	CollisionBox collisionBox = {};

	Vec3 velocity = {};
	Vec3 previousPosition = {};
	Vec3 targetPosition = {};

	bool disabled = false;
};

class PhysicsEngine {
private:
	struct WorldBox { Vec3 min, max; };
	std::unordered_map<std::string, PhysicsBody> bodies;

	static constexpr float ERROR_WINDOW = 0.001f;
	static constexpr float GROUND_CHECK_DISTANCE = 0.02f;

	float deltaTimeCounter = 0.0f;
	static constexpr float rayCastStep = 0.1f;

	inline static float physicsDeltaTime = 1.0f / 60.0f;
	static constexpr float gravity = -24.0f;
	static constexpr float jumpForce = 8.4f;
	static constexpr float maxFall = -18.0f;

	WorldBox ToWorld(const Vec3& position, const CollisionBox& box) const;
	PhysicsBody GetPhysicsBodyConst(const std::string& name) const;

public:

	static constexpr unsigned int MAX_INTERACT_DISTANCE = 5;

	void Init(Core* core);
	bool CreatePhysicsBody(const std::string& name, const Vec3& position, const Vec3& collisionSize, const Vec3& collisionOffset = {});
	PhysicsBody* GetPhysicsBody(const std::string& name);

	Vec3 GetPosition(const std::string& name) const;
	CollisionBox GetCollisionBox(const std::string& name) const;

	void SetMovementVelocity(const std::string& name, const Vec3& velocity_);
	void PhysicsBodyJump(ChunkList* chunkList, const std::string& name);

	bool AABB(const WorldBox& a, const WorldBox& b) const;
	bool CheckCollision(const Vec3& receiverPos, const Vec3& colliderPos, const CollisionBox& receiverBox, const CollisionBox& colliderBox, Vec3* displacement = nullptr) const;
	
	PhysicsBody* GetBodyAtPosition(const PhysicsBody* ignoreBody, const Vec3& position, std::string& name);
	PhysicsBody* GetBodyRayCast(const std::string ignoreBodyName, std::string& collidingBodyName, const Vec3& origin, const Vec3& direction, const float maxDistance);

	bool GetChunkCollisions(ChunkList* chunkList, const Vec3& worldPosition, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions);
	void UpdateChunkCollision(ChunkList* chunkList, PhysicsBody* physicsBody, Vec3& displacement);
	bool IsCollidingBlocks(ChunkList* chunkList, const PhysicsBody* physicsBody, const Vec3& displacement);
	bool IsGrounded(ChunkList* chunkList, const PhysicsBody* physicsBody);
	
	void PhysicsUpdate(ChunkList* chunkList, const float& deltaTime);
};
