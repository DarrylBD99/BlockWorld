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
	static inline const std::unordered_map<BlockType, bool> blockSolidState = {
		{ BlockType::Air , false },
		{ BlockType::Temp , true },
		{ BlockType::Dirt , true },
		{ BlockType::Grass , true },
	};

	static inline const std::unordered_map<BlockType, std::vector<uint8_t>> blockTextures = {
		{ BlockType::Temp , { 0, 0, 0, 0, 0, 0 } },
		{ BlockType::Dirt , { 1, 1, 1, 1, 1, 1 } },
		{ BlockType::Grass , { 2, 2, 2, 2, 3, 1 } },
	};

	static inline const std::unordered_map<BlockType, BlockModel> blockModel = {
		{ BlockType::Temp , BlockModel::Cube },
		{ BlockType::Dirt , BlockModel::Cube },
		{ BlockType::Grass , BlockModel::Cube },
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

	static inline std::unordered_map<BlockModel, std::vector<CollisionBox>> collisionBoxes = {
		{ BlockModel::Cube, std::vector<CollisionBox>{ { Vec3(1.0f), Vec3(0.0f) } }},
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
		auto it = blockTextures.find(type);
		if (it == blockTextures.end()) return 0;

		if (faceIndex >= it->second.size())
			return it->second[0];
		
		return it->second[faceIndex];
	}

	bool IsSolid() const {
		auto it = blockSolidState.find(type);
		if (it == blockSolidState.end()) return false;

		return it->second;
	}

	BlockType GetType() const {
		return type;
	}

	BlockModel GetModel() const {
		auto it = blockModel.find(type);
		if (it == blockModel.end()) return BlockModel::Cube;

		return it->second;
	}

	Block() {
		Init(BlockType::Air);
	}
};