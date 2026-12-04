#pragma once

#include "Math.h"
#include "Boiler/Mesh.hpp"

#define DB_PERLIN_IMPL
#include "Boiler/db_perlin.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>
#include <deque>
#include <unordered_set>
#include <mutex>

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

	static int GetSurfaceHeight(float worldX, float worldZ) {
		float noise = db::perlin(worldX * NOISE_FREQUENCY, worldZ * NOISE_FREQUENCY);
		return (int)std::ceil(noise * WORLD_HEIGHT * 0.6f);
	}

	static inline const std::vector<std::string> TextureList = {
		"BlockTextures/Temp.png",
		"BlockTextures/Dirt.png",
		//"BlockTextures/GrassSide.png",
		//"BlockTextures/GrassTop.png"
	};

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

	std::vector<Chunk*> neighbors{ 6, nullptr };

private:
	ChunkMeshData meshData;

	union {
		BlockType d1[DATA_SIZE] = {};
		BlockType d3[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];
	} chunkData;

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

		meshData.worldPosition = chunkPosition * CHUNK_SIZE;

		const int baseY = (int)meshData.worldPosition.y;

		for (unsigned int z = 0; z < CHUNK_SIZE; z++) {
			for (unsigned int x = 0; x < CHUNK_SIZE; x++) {
				const int top = GetSurfaceHeight(meshData.worldPosition.x + x, meshData.worldPosition.z + z);
				const int yMax = std::clamp(top - baseY, 0, (int)CHUNK_SIZE);

				for (int y = 0; y < yMax; y++) {
					// Make Block Type Grass if block is at surface
					BlockType blockType = (baseY + y == top - 1) ? BlockType::Temp : BlockType::Dirt;
					SetBlock(x, y, z, blockType);
				}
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

	bool IsBlockSolid(const int x, const int y, const int z, const Chunk* neighbor = nullptr) const {
		if (x < 0 || y < 0 || z < 0 || x >= (int)CHUNK_SIZE || y >= (int)CHUNK_SIZE || z >= (int)CHUNK_SIZE) {
			if (neighbor == nullptr) return false;

			if (x < 0) return neighbor->IsBlockSolid(CHUNK_SIZE - 1, y, z);
			if (x >= (int)CHUNK_SIZE) return neighbor->IsBlockSolid(0, y, z);
			if (y < 0) return neighbor->IsBlockSolid(x, CHUNK_SIZE - 1, z);
			if (y >= (int)CHUNK_SIZE) return neighbor->IsBlockSolid(x, 0, z);
			if (z < 0) return neighbor->IsBlockSolid(x, y, CHUNK_SIZE - 1);
			if (z >= (int)CHUNK_SIZE) return neighbor->IsBlockSolid(x, y, 0);
			return false;
		}

		return IsBlockSolid(chunkData.d3[z][y][x]);
	}

	ChunkMeshData& UpdateMeshData() {
		meshData.vertices.clear();
		meshData.indices.clear();

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			const BlockType type = chunkData.d1[i];
			if (type == BlockType::Air) continue;
			const BlockData& block = blockData.at(type);
			int x = i % CHUNK_SIZE;
			int y = (i / CHUNK_SIZE) % CHUNK_SIZE;
			int z = i / (CHUNK_SIZE * CHUNK_SIZE);

			Vec3 offset{ float(x), float(y), float(z) };
			for (unsigned int f = 0; f < 6; f++) { // loop through each face
				const Chunk* neighbor = neighbors[f];
				CubeFace face = cubeFaces[f];

				int faceX = x + (int)face.normal.x;
				int faceY = y + (int)face.normal.y;
				int faceZ = z + (int)face.normal.z;

				// Render Faces if next to Air
				if (!IsBlockSolid(faceX, faceY, faceZ, neighbor))
					Mesh::CreateCubePlane(meshData.vertices, meshData.indices, face.normal, face.up, offset, block.textureIndex[f]);
			}
		}

		return meshData;
	}

	bool HasMesh() const { return !meshData.indices.empty(); }

	ChunkMeshData& GetMeshData() {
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
		x = (int)vec.x;
		y = (int)vec.y;
		z = (int)vec.z;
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
	std::deque<Chunk*> chunkQueue;
	std::unordered_set<Chunk*> queuedChunks;
	std::mutex chunksMutex;

	void Init(Core* core, Renderer* renderer) {
		renderer->LoadTextures(core, Chunk::TextureList);
	}

	void AddChunkToQueue(Chunk* chunk) {
		if (queuedChunks.contains(chunk)) return;

		{
			std::lock_guard lock(chunksMutex);
			chunkQueue.push_back(chunk);
			queuedChunks.emplace(chunk);
		}
	}

	// Returns nullptr if this chunk was already generated (so it is only ever queued once)
	Chunk* GenerateChunk(Vec3 chunkPosition) {
		ChunkCoord chunkCoord;
		chunkCoord.GetFromVec3(chunkPosition);

		auto [iteration, inserted] = chunks.try_emplace(chunkCoord);
		if (!inserted) return nullptr;

		Chunk& chunk = iteration->second;
		chunk.InitChunk(chunkPosition);

		for (unsigned int i = 0; i < 6; i++) {
			Vec3 neighborOffset = Chunk::cubeFaces[i].normal;
			ChunkCoord neighborChunkCoord = { chunkCoord.x + (int)neighborOffset.x, chunkCoord.y + (int)neighborOffset.y, chunkCoord.z + (int)neighborOffset.z };
			
			auto it = chunks.find(neighborChunkCoord);
			if (it == chunks.end()) continue;

			Chunk* neighbor = &it->second;
			chunk.neighbors[i] = neighbor;

			int inverseOffset = (i % 2 == 0) ? 1 : -1;
			neighbor->neighbors[i + inverseOffset] = &chunk;
			
			AddChunkToQueue(neighbor);
			
		}

		AddChunkToQueue(&chunk);
		return &chunk;
	}
};