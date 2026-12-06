#pragma once

#include "Boiler/Physics.hpp"

#include <cstdint>

#include <unordered_map>
#include <vector>

enum BlockType : uint8_t {
	Air = 0,
	Temp = 1,
	Dirt = 2,
	Grass = 3,
};

enum BlockModel : uint8_t {
	Cube = 0,
};

struct Face {
	Vec3 normal;
	Vec3 up;
};

class Block {
private:
	static constexpr bool blockSolidState[] = {
		false,
		true,
		true,
		true,
	};

	static constexpr uint8_t blockTextures[][6] = {
		{ 0, 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0, 0 },
		{ 1, 1, 1, 1, 1, 1 },
		{ 2, 2, 2, 2, 3, 1 },
	};

	static constexpr uint8_t blockTextureCount[] = {
		6,
		6,
		6,
		6,
	};

	static constexpr BlockModel blockModel[] = {
		BlockModel::Cube,
		BlockModel::Cube,
		BlockModel::Cube,
		BlockModel::Cube
	};

	static inline std::unordered_map<BlockModel, std::vector<CollisionBox>> collisionBoxes = {
		{ BlockModel::Cube, std::vector<CollisionBox>{ { Vec3(1.0f), Vec3(0.0f) } }},
	};

	BlockType type;

public:
	static inline const std::vector<std::string> textureList = {
		"BlockTextures/Temp.png",
		"BlockTextures/Dirt.png",
		"BlockTextures/GrassSide.png",
		"BlockTextures/GrassTop.png"
	};

	static inline const Face cubeFaces[6] = {
		{ Vec3(0, 0, 1), Vec3(0, 1, 0) },   // north
		{ Vec3(0, 0,-1), Vec3(0, 1, 0) },   // south
		{ Vec3(1, 0, 0), Vec3(0, 1, 0) },   // east
		{ Vec3(-1, 0, 0), Vec3(0, 1, 0) },   // west
		{ Vec3(0, 1, 0), Vec3(0, 0, 1) },   // top
		{ Vec3(0,-1, 0), Vec3(0, 0, 1) }   // bottom
	};


	void Init(BlockType type_) {
		type = type_;
	}

	std::vector<CollisionBox> GetCollisionBoxes() const {
		if (type == BlockType::Air) return {};

		auto it = collisionBoxes.find(GetModel());
		if (it == collisionBoxes.end()) return {};

		return it->second;
	}

	unsigned int GetTexture(unsigned int faceIndex) const {
		if (faceIndex >= blockTextureCount[type])
			return blockTextures[type][0];
		
		return blockTextures[type][faceIndex];
	}

	bool IsSolid() const {
		return blockSolidState[type];
	}

	BlockType GetType() const {
		return type;
	}

	BlockModel GetModel() const {
		return blockModel[type];
	}

	Block() {
		Init(BlockType::Air);
	}
};