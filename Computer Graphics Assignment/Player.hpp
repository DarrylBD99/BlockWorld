#pragma once
#include "Boiler/Math.h"

#include <utility>

class Player {
private:
	bool definedChunkPos = false;
	int chunkPosX, chunkPosZ;

public:
	Vec3 worldPosition;
	Vec3 lookingDirection;

	std::pair<int, int> GetPlayerChunkPos() const {
		return { chunkPosX, chunkPosZ };
	}

	void UpdateChunkPos(const unsigned int chunkSize) {
		chunkPosX = std::floor(worldPosition.x / chunkSize);
		chunkPosZ = std::floor(worldPosition.z / chunkSize);
	}
};