#pragma once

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
	BlockType chunkData[DATA_SIZE] = {};

public:
	void SetBlock(const int index, const BlockType blockID) {
		if (index < 0 || index > DATA_SIZE) {
			std::string message = "Chunk Data Index " + std::to_string(index) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData[index] = blockID;
	}
	
	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		int index = z + CHUNK_SIZE * (y + CHUNK_SIZE * x);
		SetBlock(index, blockID);
	}

	GameObject CreateGameObject(Core* core, MeshManager* meshManager) {
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			if (chunkData[i] == BlockType::Air) continue;
			int z = i % CHUNK_SIZE;
			int y = (i / CHUNK_SIZE) % CHUNK_SIZE;
			int x = i / (CHUNK_SIZE * CHUNK_SIZE);

			Mesh::CreateCube(vertices, indices, { float(x), float(y), float(z) });
		}

		Mesh* mesh = meshManager->Add(core, "Chunk", vertices, indices);

		return { mesh, Vec3{ 0.0f } };
	}
};