#pragma once

#include <string>
#include <unordered_map>

#include "Math.h"

struct CollisionBox {
	Vec3 size;
	Vec3 offset;
};

struct PhysicsBody {
	Vec3 position;
	CollisionBox collisionBox;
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

	PhysicsBody GetPhysicsBodyConst(std::string name) const {
		auto it = bodies.find(name);
		if (it == bodies.end()) return {};

		return it->second;
	}

public:

	bool CreatePhysicsBody(std::string name, const Vec3& position, const Vec3& collisionSize, const Vec3& collisionOffset = {}) {
		auto [it, inserted] = bodies.try_emplace(name);
		if (!inserted) return false;

		PhysicsBody& body = it->second;
		body.position = position;
		body.collisionBox = { collisionSize, collisionOffset };

		return true;
	}

	PhysicsBody* GetPhysicsBody(std::string name) {
		auto it = bodies.find(name);
		if (it == bodies.end()) return nullptr;

		return &it->second;
	}

	Vec3 GetPosition(std::string name) const {
		return GetPhysicsBodyConst(name).position;
	}

	CollisionBox GetCollisionBox(std::string name) const {
		return GetPhysicsBodyConst(name).collisionBox;
	}

	bool AABB(const WorldBox& a, const WorldBox& b) const {
		return	a.min.x < b.max.x && a.max.x > b.min.x &&
				a.min.y < b.max.y && a.max.y > b.min.y &&
				a.min.z < b.max.z && a.max.z > b.min.z;
	}

	bool CheckCollision(const Vec3& receiverPos, const Vec3& colliderPos, const CollisionBox& receiverBox, const CollisionBox& colliderBox, Vec3* velocity = nullptr) const {
		WorldBox a = ToWorld(receiverPos, receiverBox);
		WorldBox b = ToWorld(colliderPos, colliderBox);

		if (velocity == nullptr) {
			return AABB(a, b);
		}

		bool hasCollision = false;

		Vec3 position = receiverPos;

		// Check X Axis first, then Y axis and Z (prevent kick back behaviour when hugging wall)
		for (unsigned int i = 0; i < 3; i++) {
			// Adds velocity into positions
			Vec3 movedPos = position;
			movedPos.v[i] += velocity->v[i];

			a = ToWorld(movedPos, receiverBox);

			// Use Basic AABB to check collision between boxes
			if (!AABB(a, b)) continue;

			hasCollision = true;

			float newPosition = position.v[i];

			// subtract velocity based on collision on Axis
			if (velocity->v[i] > 0.0f) newPosition = b.min.v[i] - receiverBox.size.v[i] - receiverBox.offset.v[i] - ERROR_WINDOW;
			else if (velocity->v[i] < 0.0f) newPosition = b.max.v[i] - receiverBox.offset.v[i] + ERROR_WINDOW;

			velocity->v[i] = newPosition - receiverPos.v[i];
			position.v[i] = newPosition;
		}

		return hasCollision;
	}
};