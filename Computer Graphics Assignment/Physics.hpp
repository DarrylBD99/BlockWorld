#pragma once

#include <algorithm>
#include <cmath>
#include <queue>
#include <string>
#include <unordered_map>

#include "Boiler/Math.h"
#include "Boiler/CollisionBox.hpp"
#include "Boiler/Core.hpp"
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

	WorldBox ToWorld(const Vec3& position, const CollisionBox& box) const {
		const Vec3 localBox = position + box.offset;
		return { localBox, localBox + box.size };
	}

	static constexpr float ERROR_WINDOW = 0.001f;
	static constexpr float GROUND_CHECK_DISTANCE = 0.02f;

	float deltaTimeCounter = 0.0f;
	static constexpr float rayCastStep = 0.1f;

	inline static float physicsDeltaTime = 1.0f / 60.0f;
	static constexpr float gravity = -24.0f;
	static constexpr float jumpForce = 8.4f;
	static constexpr float maxFall = -18.0f;

	PhysicsBody GetPhysicsBodyConst(const std::string& name) const {
		auto it = bodies.find(name);
		if (it == bodies.end()) return {};

		return it->second;
	}

public:

	static constexpr unsigned int MAX_INTERACT_DISTANCE = 5;

	void Init(Core* core) {
		physicsDeltaTime = 1.0f / float(core->GetRefreshRate());
	}

	bool CreatePhysicsBody(const std::string& name, const Vec3& position, const Vec3& collisionSize, const Vec3& collisionOffset = {}) {
		auto [it, inserted] = bodies.try_emplace(name);
		if (!inserted) return false;

		PhysicsBody& body = it->second;
		body.position = position;
		body.previousPosition = position;
		body.targetPosition = position;
		body.collisionBox = { collisionSize, collisionOffset };
		return true;
	}

	PhysicsBody* GetPhysicsBody(const std::string& name) {
		auto it = bodies.find(name);
		if (it == bodies.end()) return nullptr;

		return &it->second;
	}

	Vec3 GetPosition(const std::string& name) const {
		return GetPhysicsBodyConst(name).position;
	}

	CollisionBox GetCollisionBox(const std::string& name) const {
		return GetPhysicsBodyConst(name).collisionBox;
	}

	void SetMovementVelocity(const std::string& name, const Vec3& velocity_) {
		PhysicsBody* body = GetPhysicsBody(name);
		if (body == nullptr) return;

		body->velocity.x = velocity_.x;
		body->velocity.z = velocity_.z;
		return;
	}

	bool AABB(const WorldBox& a, const WorldBox& b) const {
		return	a.min.x < b.max.x && a.max.x > b.min.x &&
				a.min.y < b.max.y && a.max.y > b.min.y &&
				a.min.z < b.max.z && a.max.z > b.min.z;
	}

	bool CheckCollision(const Vec3& receiverPos, const Vec3& colliderPos, const CollisionBox& receiverBox, const CollisionBox& colliderBox, Vec3* displacement = nullptr) const {
		WorldBox a = ToWorld(receiverPos, receiverBox);
		WorldBox b = ToWorld(colliderPos, colliderBox);

		if (displacement == nullptr) return AABB(a, b);

		bool hasCollision = false;
		Vec3 position = receiverPos;

		// Resolve X, then Y, then Z to avoid pushing the player backwards along walls.
		for (unsigned int i = 0; i < 3; i++) {
			Vec3 movedPos = position;
			movedPos.v[i] += displacement->v[i];
			a = ToWorld(movedPos, receiverBox);

			if (!AABB(a, b)) continue;

			hasCollision = true;
			float newPosition = position.v[i];

			if (displacement->v[i] > 0.0f)
				newPosition = b.min.v[i] - receiverBox.size.v[i] - receiverBox.offset.v[i] - ERROR_WINDOW;
			else if (displacement->v[i] < 0.0f)
				newPosition = b.max.v[i] - receiverBox.offset.v[i] + ERROR_WINDOW;

			displacement->v[i] = newPosition - receiverPos.v[i];
			position.v[i] = newPosition;
		}

		return hasCollision;
	}

	PhysicsBody* GetBodyAtPosition(const PhysicsBody* ignoreBody, const Vec3& position) {
		WorldBox a = ToWorld(position, { });
		for (auto& entry : bodies) {
			if (entry.second.disabled) continue;
			if (&entry.second == ignoreBody) continue;

			WorldBox b = ToWorld(entry.second.position, entry.second.collisionBox);
			if (AABB(a, b)) return &entry.second;
		}

		return nullptr;
	}

	PhysicsBody* GetBodyRayCast(ChunkList* chunkList, std::string ignoreBodyName, const Vec3& origin, const Vec3& direction) {
		Vec3 blockPos, blockNormal;
		PhysicsBody* ignoreBody = GetPhysicsBody(ignoreBodyName);
		float maxDistance = float(MAX_INTERACT_DISTANCE);

		if (chunkList->RayCast(origin, direction, MAX_INTERACT_DISTANCE, blockPos, blockNormal)) {
			maxDistance = (blockPos - origin).Length();
		}
		
		Vec3 rayPositionStep = direction.Normalize() * rayCastStep;
		Vec3 rayPosition = origin;

		float distance = 0.0f;
		PhysicsBody* body = nullptr;

		while (distance < maxDistance) {
			distance += rayCastStep;
			rayPosition += rayPositionStep;

			body = GetBodyAtPosition(ignoreBody, rayPosition);
			if (body != nullptr) break;
		}

		return body;
	}

	bool GetChunkCollisions(ChunkList* chunkList, const Vec3& worldPosition, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) {
		if (chunkList == nullptr) return false;

		ChunkCoord chunkCoord = chunkList->GetChunkCoord(worldPosition);
		const Chunk* chunk = chunkList->GetChunk(chunkCoord);
		if (chunk == nullptr) return false;

		chunk->GetCollisionBoxes(chunkList->GetChunkPos(worldPosition, chunkCoord), collisionBoxes, blockPositions);
		return !(collisionBoxes.empty() || blockPositions.empty());
	}

	void UpdateChunkCollision(ChunkList* chunkList, PhysicsBody* physicsBody, Vec3& displacement) {
		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		if (physicsBody == nullptr || !GetChunkCollisions(chunkList, physicsBody->position, collisionBoxes, blockPositions)) return;

		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			const CollisionBox collisionBox = collisionBoxes.front();
			const Vec3 blockPos = blockPositions.front();

			CheckCollision(physicsBody->targetPosition, blockPos, physicsBody->collisionBox, collisionBox, &displacement);

			collisionBoxes.pop();
			blockPositions.pop();
		}
	}

	bool IsCollidingBlocks(ChunkList* chunkList, const PhysicsBody* physicsBody, const Vec3& displacement) {
		if (physicsBody == nullptr) return false;

		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		if (!GetChunkCollisions(chunkList, physicsBody->position, collisionBoxes, blockPositions)) return false;

		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			const CollisionBox collisionBox = collisionBoxes.front();
			const Vec3 blockPos = blockPositions.front();

			if (CheckCollision(physicsBody->position + displacement, blockPos,
				physicsBody->collisionBox, collisionBox))
				return true;

			collisionBoxes.pop();
			blockPositions.pop();
		}
		return false;
	}

	bool IsGrounded(ChunkList* chunkList, const PhysicsBody* physicsBody) {
		return physicsBody->velocity.y <= 0.0f && IsCollidingBlocks(chunkList, physicsBody, Vec3(0.0f, -GROUND_CHECK_DISTANCE, 0.0f));
	}

	void PhysicsBodyJump(ChunkList* chunkList, const std::string& name) {
		PhysicsBody* body = GetPhysicsBody(name);
		if (body == nullptr) return;

		if (!IsGrounded(chunkList, body)) return;
		body->velocity.y = jumpForce;
	}

	// Purpose is to prevent clipping issues
	void PhysicsUpdate(ChunkList* chunkList, const float& deltaTime) {
		if (chunkList == nullptr || deltaTime <= 0.0f) return;

		deltaTimeCounter += deltaTime;

		// Process every elapsed fixed step so frame drops won't slow physics.
		while (deltaTimeCounter >= physicsDeltaTime) {
			deltaTimeCounter -= physicsDeltaTime;

			for (auto& entry : bodies) {
				PhysicsBody& body = entry.second;

				if (body.disabled) continue;

				body.previousPosition = body.targetPosition;
				
				// Do not move in an unloaded chunk
				if (chunkList->GetChunk(chunkList->GetChunkCoord(body.targetPosition)) == nullptr) {
					body.velocity = {};
					continue;
				}

				body.velocity.y = std::max(body.velocity.y + gravity * physicsDeltaTime, maxFall);

				const bool grounded = IsGrounded(chunkList, &body);
				if (grounded) body.velocity.y = 0.0f;

				Vec3 displacement = body.velocity * physicsDeltaTime;

				UpdateChunkCollision(chunkList, &body, displacement);
				body.targetPosition = body.previousPosition + displacement;
			}
		}

		// Lerp Position to match frame rate
		float time = deltaTimeCounter / physicsDeltaTime;

		for (auto& entry : bodies) {
			PhysicsBody& body = entry.second;

			body.position = lerp(body.previousPosition, body.targetPosition, time);
		}
	}
};
