#pragma once

#include "Boiler/CollisionBox.hpp"

#include <cstdint>
#include <vector>

enum BlockType : uint8_t {
	Air = 0,
	Temp = 1,
	Dirt = 2,
	Grass = 3,
	Glass = 4,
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
		true,
	};

	static constexpr bool blockTransparentState[] = {
		false,
		false,
		false,
		false,
		true,
	};

	static constexpr uint8_t blockTextures[][6] = {
		{ 0, 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0, 0 },
		{ 1, 1, 1, 1, 1, 1 },
		{ 2, 2, 2, 2, 3, 1 },
		{ 4, 4, 4, 4, 4, 4 },
	};

	static constexpr uint8_t blockTextureCount[] = {
		6,
		6,
		6,
		6,
		6,
	};

	static constexpr BlockModel blockModel[] = {
		BlockModel::Cube,
		BlockModel::Cube,
		BlockModel::Cube,
		BlockModel::Cube,
		BlockModel::Cube,
	};

	static inline const std::vector<CollisionBox> collisionBoxes[] = {
		{ std::vector<CollisionBox>{ { Vec3(1.0f), Vec3(0.0f) } }},
	};

	BlockType type;

public:
	static inline const std::vector<std::string> textureList = {
		"BlockTextures/Temp.png",
		"BlockTextures/Dirt.png",
		"BlockTextures/GrassSide.png",
		"BlockTextures/GrassTop.png",
		"BlockTextures/Glass.png",
	};

	static inline const std::vector<std::string> normalTextureList = {
		"BlockTextures/Temp_nh.png",
		"BlockTextures/Dirt_nh.png",
		"BlockTextures/GrassSide_nh.png",
		"BlockTextures/GrassTop_nh.png",
		"BlockTextures/Glass_nh.png",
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

		return collisionBoxes[GetModel()];
	}

	unsigned int GetTexture(unsigned int faceIndex) const {
		if (faceIndex >= blockTextureCount[type])
			return blockTextures[type][0];
		
		return blockTextures[type][faceIndex];
	}

	bool IsSolid() const {
		return blockSolidState[type];
	}

	bool IsTransparent() const {
		return blockTransparentState[type];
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