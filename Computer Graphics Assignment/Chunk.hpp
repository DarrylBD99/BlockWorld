#pragma once

#include "Math.h"
#include "Boiler/Mesh.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>

enum BlockType {
	Air = 0,
	Temp = 1,
	Dirt = 2,
};

class Chunk {
public:
	static constexpr unsigned int CHUNK_SIZE = 32;
	static constexpr unsigned int DATA_SIZE = CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE;

	static inline const std::vector<std::string> TextureList = {
		"BlockTextures/Temp.png",
		"BlockTextures/Dirt.png",
		//"BlockTextures/GrassSide.png",
		//"BlockTextures/GrassTop.png"
	};

private:
	union {
		BlockType d1[DATA_SIZE] = {};
		BlockType d3[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];
	} chunkData;
	
	struct CubeFace {
		Vec3 normal;
		Vec3 up;
	};

	inline static const CubeFace cubeFaces[6] = {
		{ Vec3(0, 0, 1), Vec3(0, 1, 0) },   // north
		{ Vec3(0, 0,-1), Vec3(0, 1, 0) },   // south
		{ Vec3(1, 0, 0), Vec3(0, 1, 0) },   // east
		{ Vec3(-1, 0, 0), Vec3(0, 1, 0) },   // west
		{ Vec3(0, 1, 0), Vec3(0, 0, 1) },   // top
		{ Vec3(0,-1, 0), Vec3(0, 0, 1) }   // bottom
	};

	struct BlockData {
		bool isSolid = true;
		std::vector<unsigned int> textureIndex;
	};

	static inline const std::unordered_map<BlockType, BlockData> blockData = {
		{ BlockType::Air , { false } },
		{ BlockType::Temp , { true, { 0, 0, 0, 0, 0, 0 } } },
		{ BlockType::Dirt , { true, { 1, 1, 1, 1, 1, 1 } } },
	};

public:
	void SetBlock(const int index, const BlockType blockID) {
		if (index < 0 || index > DATA_SIZE) {
			std::string message = "Chunk Data Index " + std::to_string(index) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData.d1[index] = blockID;
	}
	
	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		int index = z + CHUNK_SIZE * (y + CHUNK_SIZE * x);
		SetBlock(index, blockID);
	}

	bool IsBlockSolid(const BlockType& blockType) const {
		return blockData.at(blockType).isSolid;
	}

	bool IsBlockSolid(const int index) const {
		if (index < 0 || index > DATA_SIZE) return false;

		return IsBlockSolid(chunkData.d1[index]);
	}

	bool IsBlockSolid(const int x, const int y, const int z) const {
		if (x < 0 || y < 0 || z < 0 || x >= CHUNK_SIZE || y >= CHUNK_SIZE || z >= CHUNK_SIZE)
			return false;

		return IsBlockSolid(chunkData.d3[z][y][x]);
	}

	GameObject CreateGameObject(Core* core, MeshManager* meshManager) {
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			const BlockData& block = blockData.at(chunkData.d1[i]);

			if (!block.isSolid) continue;
			int z = i % CHUNK_SIZE;
			int y = (i / CHUNK_SIZE) % CHUNK_SIZE;
			int x = i / (CHUNK_SIZE * CHUNK_SIZE);

			Vec3 offset{ float(x), float(y), float(z) };
			for (unsigned int i = 0; i < 6; i++) { // loop through each face
				CubeFace face = cubeFaces[i];
				
				int faceX = x + (int)face.normal.x;
				int faceY = y + (int)face.normal.y;
				int faceZ = z + (int)face.normal.z;
				
				// Render Faces if next to Air
				if (!IsBlockSolid(faceX, faceY, faceZ))
					Mesh::CreateCubePlane(vertices, indices, face.normal, face.up, offset, block.textureIndex[i]);
			}
		}

		Mesh* mesh = meshManager->Add(core, "Chunk", vertices, indices);

		return { mesh, Vec3{ 0.0f }, 1.0f, TextureList };
	}
};