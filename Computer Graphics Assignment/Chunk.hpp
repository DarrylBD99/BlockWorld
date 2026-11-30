#pragma once

#include "Math.h"
#include "Boiler/Mesh.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>

enum BlockType {
	Air = 0,
	Temp = 1
};

class Chunk {
public:
	static constexpr unsigned int CHUNK_SIZE = 16;
	static constexpr unsigned int DATA_SIZE = CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE;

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

	bool IsBlockAir(const int index) {
		if (index < 0 || index > DATA_SIZE) return true;

		return chunkData.d1[index] == BlockType::Air;
	}

	bool IsBlockAir(const int x, const int y, const int z) {
		if (x < 0 || y < 0 || z < 0 || x >= CHUNK_SIZE || y >= CHUNK_SIZE || z >= CHUNK_SIZE)
			return true;

		return chunkData.d3[z][y][x] == BlockType::Air;
	}

	GameObject CreateGameObject(Core* core, MeshManager* meshManager) {
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			if (IsBlockAir(i)) continue;
			int z = i % CHUNK_SIZE;
			int y = (i / CHUNK_SIZE) % CHUNK_SIZE;
			int x = i / (CHUNK_SIZE * CHUNK_SIZE);

			Vec3 offset{ float(x), float(y), float(z) };
			for (const CubeFace& face : cubeFaces) { // loop through each face
				int faceX = x + (int)face.normal.x;
				int faceY = y + (int)face.normal.y;
				int faceZ = z + (int)face.normal.z;
				
				// Render Faces if next to Air
				if (IsBlockAir(faceX, faceY, faceZ))
					Mesh::CreateCubePlane(vertices, indices, face.normal, face.up, offset);
			}
		}

		Mesh* mesh = meshManager->Add(core, "Chunk", vertices, indices);

		return { mesh, Vec3{ 0.0f } };
	}
};