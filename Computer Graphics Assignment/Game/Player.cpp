#include "Player.hpp"

Vec3 Player::GetCameraPos() const {
	return worldPosition + cameraOffset;
}

Vec3 Player::GetLookingDirection() const {
	return lookingDirection;
}

void Player::SetLookingDirection(const Vec3& lookingDirection_) {
	lookingDirection = lookingDirection_;
}

Vec3 Player::GetWorldPosition() const {
	return worldPosition;
}

void Player::UpdateWorldPosition(PhysicsEngine* physicsEngine) {
	worldPosition = physicsEngine->GetPosition(physicsBodyName);
}

Matrix Player::GetViewMatrix() {
	Vec3 cameraPos = GetCameraPos();

	return Matrix::LookatMatrix(cameraPos, cameraPos + lookingDirection, Vec3(0, 1, 0));
}

void Player::SetVelocity(PhysicsEngine* physicsEngine, const Vec3& velocity) {
	physicsEngine->SetMovementVelocity(physicsBodyName, velocity);
}

void Player::Init(const Vec3& position, PhysicsEngine* physicsEngine) {
	worldPosition = position;

	physicsEngine->CreatePhysicsBody(physicsBodyName, position, Vec3(0.6f, 2.0f, 0.6f), Vec3(-0.2f, 0.0f, -0.2f));
}