#include "Physics.hpp"

PhysicsEngine::WorldBox PhysicsEngine::ToWorld(const Vec3& position, const CollisionBox& box) const {
	const Vec3 localBox = position + box.offset;
	return { localBox, localBox + box.size };
}

PhysicsBody PhysicsEngine::GetPhysicsBodyConst(const std::string& name) const {
	auto it = bodies.find(name);
	if (it == bodies.end()) return {};

	return it->second;
}

void PhysicsEngine::Init(Core* core) {
	physicsDeltaTime = 1.0f / float(core->GetRefreshRate());
}

bool PhysicsEngine::CreatePhysicsBody(const std::string& name, const Vec3& position, const Vec3& collisionSize, const Vec3& collisionOffset) {
	auto [it, inserted] = bodies.try_emplace(name);
	if (!inserted) return false;

	PhysicsBody& body = it->second;
	body.position = position;
	body.previousPosition = position;
	body.targetPosition = position;
	body.collisionBox = { collisionSize, collisionOffset };
	return true;
}

PhysicsBody* PhysicsEngine::GetPhysicsBody(const std::string& name) {
	auto it = bodies.find(name);
	if (it == bodies.end()) return nullptr;

	return &it->second;
}

Vec3 PhysicsEngine::GetPosition(const std::string& name) const {
	return GetPhysicsBodyConst(name).position;
}

CollisionBox PhysicsEngine::GetCollisionBox(const std::string& name) const {
	return GetPhysicsBodyConst(name).collisionBox;
}

void PhysicsEngine::SetMovementVelocity(const std::string& name, const Vec3& velocity_) {
	PhysicsBody* body = GetPhysicsBody(name);
	if (body == nullptr) return;

	body->velocity.x = velocity_.x;
	body->velocity.z = velocity_.z;
	return;
}

bool PhysicsEngine::AABB(const WorldBox& a, const WorldBox& b) const {
	return	a.min.x < b.max.x && a.max.x > b.min.x &&
		a.min.y < b.max.y && a.max.y > b.min.y &&
		a.min.z < b.max.z && a.max.z > b.min.z;
}

bool PhysicsEngine::CheckCollision(const Vec3& receiverPos, const Vec3& colliderPos, const CollisionBox& receiverBox, const CollisionBox& colliderBox, Vec3* displacement) const {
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

PhysicsBody* PhysicsEngine::GetBodyAtPosition(const PhysicsBody* ignoreBody, const Vec3& position, std::string& name) {
	WorldBox a = ToWorld(position, {});
	for (auto& entry : bodies) {
		if (entry.second.disabled) continue;
		if (&entry.second == ignoreBody) continue;

		name = entry.first;
		WorldBox b = ToWorld(entry.second.position, entry.second.collisionBox);
		if (AABB(a, b)) return &entry.second;
	}

	return nullptr;
}

PhysicsBody* PhysicsEngine::GetBodyRayCast(const std::string ignoreBodyName, std::string& collidingBodyName, const Vec3& origin, const Vec3& direction, const float maxDistance) {
	PhysicsBody* ignoreBody = GetPhysicsBody(ignoreBodyName);

	Vec3 rayPositionStep = direction.Normalize() * rayCastStep;
	Vec3 rayPosition = origin;

	float distance = 0.0f;
	PhysicsBody* body = nullptr;

	while (distance < maxDistance) {
		distance += rayCastStep;
		rayPosition += rayPositionStep;

		body = GetBodyAtPosition(ignoreBody, rayPosition, collidingBodyName);
		if (body != nullptr) break;
	}

	return body;
}

bool PhysicsEngine::GetChunkCollisions(ChunkList* chunkList, const Vec3& worldPosition, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) {
	if (chunkList == nullptr) return false;

	ChunkCoord chunkCoord = chunkList->GetChunkCoord(worldPosition);
	const Chunk* chunk = chunkList->GetChunk(chunkCoord);
	if (chunk == nullptr) return false;

	chunk->GetCollisionBoxes(chunkList->GetChunkPos(worldPosition, chunkCoord), collisionBoxes, blockPositions);
	return !(collisionBoxes.empty() || blockPositions.empty());
}

void PhysicsEngine::UpdateChunkCollision(ChunkList* chunkList, PhysicsBody* physicsBody, Vec3& displacement) {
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

bool PhysicsEngine::IsCollidingBlocks(ChunkList* chunkList, const PhysicsBody* physicsBody, const Vec3& displacement) {
	if (physicsBody == nullptr) return false;

	std::queue<CollisionBox> collisionBoxes;
	std::queue<Vec3> blockPositions;

	if (!GetChunkCollisions(chunkList, physicsBody->targetPosition, collisionBoxes, blockPositions)) return false;

	while (!(collisionBoxes.empty() || blockPositions.empty())) {
		const CollisionBox collisionBox = collisionBoxes.front();
		const Vec3 blockPos = blockPositions.front();

		if (CheckCollision(physicsBody->targetPosition + displacement, blockPos,
			physicsBody->collisionBox, collisionBox))
			return true;

		collisionBoxes.pop();
		blockPositions.pop();
	}
	return false;
}

bool PhysicsEngine::IsGrounded(ChunkList* chunkList, const PhysicsBody* physicsBody) {
	return physicsBody->velocity.y <= 0.0f && IsCollidingBlocks(chunkList, physicsBody, Vec3(0.0f, -GROUND_CHECK_DISTANCE, 0.0f));
}

void PhysicsEngine::PhysicsBodyJump(ChunkList* chunkList, const std::string& name) {
	PhysicsBody* body = GetPhysicsBody(name);
	if (body == nullptr) return;

	if (!IsGrounded(chunkList, body)) return;
	body->velocity.y = jumpForce;
}

// Main purpose is to prevent clipping issues/tunneling
void PhysicsEngine::PhysicsUpdate(ChunkList* chunkList, const float& deltaTime) {
	if (chunkList == nullptr || deltaTime <= 0.0f) return;

	deltaTimeCounter += deltaTime;

	// Process every elapsed fixed step so frame drops won't slow physics.
	while (deltaTimeCounter >= physicsDeltaTime) {
		deltaTimeCounter -= physicsDeltaTime;

		for (auto& entry : bodies) {
			PhysicsBody& body = entry.second;

			if (body.disabled) continue;

			body.previousPosition = body.targetPosition;

			// Do not move in an unloaded chunk or a chunk that is not initialized
			Chunk* chunk = chunkList->GetChunk(chunkList->GetChunkCoord(body.targetPosition));

			if (chunk == nullptr || !chunk->initialized) {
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