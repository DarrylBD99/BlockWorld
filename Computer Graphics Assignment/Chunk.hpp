#pragma once

#include "Math.h"
#include "Boiler/Mesh.hpp"

#define DB_PERLIN_IMPL
#include "Boiler/db_perlin.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>

enum BlockType : uint8_t {
	Air = 0,
	Temp = 1,
	Dirt = 2,
};

class Chunk {
public:
	struct ChunkMeshData {
		std::string name = "CHUNK";
		Vec3 worldPosition;
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;
	};

	static constexpr float NOISE_FREQUENCY = 0.01f;

	static constexpr unsigned int CHUNK_SIZE = 32;
	static constexpr unsigned int DATA_SIZE = CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE;
	static constexpr unsigned int WORLD_HEIGHT = 60;

	static inline const std::vector<std::string> TextureList = {
		"BlockTextures/Temp.png",
		"BlockTextures/Dirt.png",
		//"BlockTextures/GrassSide.png",
		//"BlockTextures/GrassTop.png"
	};

private:
	ChunkMeshData meshData;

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
	void InitChunk(Vec3 chunkPosition) {
		meshData.name = "Chunk_" +
			std::to_string((int)chunkPosition.x) + "_" +
			std::to_string((int)chunkPosition.y) + "_" +
			std::to_string((int)chunkPosition.z);

		meshData.worldPosition = chunkPosition * CHUNK_SIZE ;

		unsigned int x = 0;
		unsigned int z = 0;

		for (unsigned int i = 0; i < CHUNK_SIZE * CHUNK_SIZE; i++) {
			float noiseBase = db::perlin((x + meshData.worldPosition.x) * NOISE_FREQUENCY, (z + meshData.worldPosition.z) * NOISE_FREQUENCY);
			float terrainElevation = noiseBase * WORLD_HEIGHT * 0.6f;
			float localHeight = terrainElevation - meshData.worldPosition.y;
			bool hasDirtOnTop = (localHeight < CHUNK_SIZE);

			unsigned int yMax = std::ceil(std::clamp(localHeight, 0.0f, (float)CHUNK_SIZE));

			for (unsigned int y = 0; y < yMax; y++) {
				BlockType blockType = (hasDirtOnTop && y == (yMax - 1)) ? BlockType::Temp : BlockType::Dirt;
				SetBlock(x, y, z, blockType);
			}

			x += 1;
			if (x >= CHUNK_SIZE) {
				x -= CHUNK_SIZE;
				z += 1;
			}
		}
	}

	void SetBlock(const int index, const BlockType blockID) {
		if (index < 0 || index >= DATA_SIZE) {
			std::string message = "Chunk Data Index " + std::to_string(index) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData.d1[index] = blockID;
	}
	
	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		int index = x + CHUNK_SIZE * (y + CHUNK_SIZE * z);
		SetBlock(index, blockID);
	}

	bool IsBlockSolid(const BlockType& blockType) const {
		return blockData.at(blockType).isSolid;
	}

	bool IsBlockSolid(const int index) const {
		if (index < 0 || index >= DATA_SIZE) return false;

		return IsBlockSolid(chunkData.d1[index]);
	}

	bool IsBlockSolid(const int x, const int y, const int z) const {
		if (x < 0 || y < 0 || z < 0 || x >= CHUNK_SIZE || y >= CHUNK_SIZE || z >= CHUNK_SIZE)
			return false;

		return IsBlockSolid(chunkData.d3[z][y][x]);
	}

	ChunkMeshData& UpdateMeshData() {
		meshData.vertices.clear();
		meshData.indices.clear();

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			const BlockData& block = blockData.at(chunkData.d1[i]);

			if (!block.isSolid) continue;
			int x = i % CHUNK_SIZE;
			int y = (i / CHUNK_SIZE) % CHUNK_SIZE;
			int z = i / (CHUNK_SIZE * CHUNK_SIZE);

			Vec3 offset{ float(x), float(y), float(z) };
			for (unsigned int f = 0; f < 6; f++) { // loop through each face
				CubeFace face = cubeFaces[f];

				int faceX = x + (int)face.normal.x;
				int faceY = y + (int)face.normal.y;
				int faceZ = z + (int)face.normal.z;

				// Render Faces if next to Air
				if (!IsBlockSolid(faceX, faceY, faceZ))
					Mesh::CreateCubePlane(meshData.vertices, meshData.indices, face.normal, face.up, offset, block.textureIndex[f]);
			}
		}

		return meshData;
	}

	ChunkMeshData& GetMeshData() {
		if (meshData.vertices.empty() || meshData.indices.empty())
			return UpdateMeshData();

		return meshData;
	}

	GameObject GetGameObject(Core* core, MeshManager* meshManager) {
		Mesh* mesh = meshManager->Get(meshData.name);

		if (mesh == nullptr) {
			mesh = meshManager->Add(core, meshData.name, meshData.vertices, meshData.indices);
		}

		return { mesh, meshData.worldPosition, 1.0f, TextureList };
	}
};

struct ChunkCoord {
	int x = 0, y = 0, z = 0;

	bool operator==(const ChunkCoord&) const = default;

	void GetFromVec3(const Vec3& vec) {
		x = vec.x;
		y = vec.y;
		z = vec.z;
	}
};

template <>
struct std::hash<ChunkCoord> {
	size_t operator()(const ChunkCoord& coord) const {
		return ((size_t)(unsigned)coord.x) ^ ((size_t)(unsigned)coord.y << 12) ^ ((size_t)(unsigned)coord.z << 24);
	}
};

class ChunkGenerator {
private:
	double heightMap;
	
	std::unordered_map<ChunkCoord, Chunk> chunks;

public:

	void Init(Core* core, Renderer* renderer) {
		renderer->LoadTextures(core, Chunk::TextureList);
	}

	Chunk& GenerateChunk(Vec3 chunkPosition) {
		ChunkCoord chunkCoord;
		chunkCoord.GetFromVec3(chunkPosition);

		if (chunks.contains(chunkCoord)) return chunks.at(chunkCoord);

		// Generate Chunk
		Chunk& chunk = chunks[chunkCoord];
		chunk.InitChunk(chunkPosition);
		chunk.UpdateMeshData();

		return chunk;
	}
};