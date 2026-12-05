#pragma once

#include "Boiler/Math.h"
#include "Boiler/Mesh.hpp"
#include "Block.hpp"

#define DB_PERLIN_IMPL
#include "Boiler/db_perlin.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>
#include <deque>
#include <unordered_set>

class Chunk {
public:
	static constexpr float NOISE_FREQUENCY = 0.01f;

	static constexpr unsigned int CHUNK_SIZE = 32;
	static constexpr unsigned int CHUNK_HEIGHT = 256;
	static constexpr unsigned int DATA_SIZE = CHUNK_SIZE * CHUNK_SIZE * CHUNK_HEIGHT;
	static constexpr unsigned int SURFACE_START = 200;
	static constexpr unsigned int SURFACE_HEIGHT = CHUNK_HEIGHT - SURFACE_START;

	static int GetSurfaceHeight(float worldX, float worldZ) {
		float noise = db::perlin(worldX * NOISE_FREQUENCY, worldZ * NOISE_FREQUENCY);
		return SURFACE_START + (int)std::ceil(noise * SURFACE_HEIGHT * 0.6f);
	}

	std::vector<Chunk*> neighbors{ 4, nullptr };

private:
	Block chunkData[DATA_SIZE] = {};

	std::string name = "CHUNK";
	Vec3 worldPosition;

public:
	void InitChunk(int chunkX, int chunkZ) {
		name = "Chunk_" +
			std::to_string((int)chunkX) + "_" +
			std::to_string((int)chunkZ);

		worldPosition = Vec3{ (float)chunkX, 0, (float)chunkZ } * CHUNK_SIZE;

		for (unsigned int z = 0; z < CHUNK_SIZE; z++) {
			for (unsigned int x = 0; x < CHUNK_SIZE; x++) {
				const int top = GetSurfaceHeight(worldPosition.x + x, worldPosition.z + z);

				for (int y = 0; y < top; y++) {
					// Make Block Type Grass if block is at surface
					BlockType blockType = (y == top - 1) ? BlockType::Grass : BlockType::Dirt;
					SetBlock(x, y, z, blockType);
				}
			}
		}
	}

	int GetIndex(const int x, const int y, const int z) const {
		return y + CHUNK_HEIGHT * (x + CHUNK_SIZE * z);
	}

	void SetBlock(const int index, const BlockType blockID) {
		if (index < 0 || index >= DATA_SIZE) {
			std::string message = "Chunk Data Index " + std::to_string(index) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData[index].Init(blockID);
	}

	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		SetBlock(GetIndex(x, y, z), blockID);
	}

	bool IsBlockSolid(const int index) const {
		if (index < 0 || index >= DATA_SIZE) return false;

		return chunkData[index].IsSolid();
	}

	bool IsBlockSolid(const int x, const int y, const int z, const Chunk* neighbor = nullptr) const {
		if (y < 0 || y >= (int)CHUNK_HEIGHT)
			return false;
		
		if (x < 0 || z < 0 || x >= (int)CHUNK_SIZE || z >= (int)CHUNK_SIZE) {
			if (neighbor == nullptr) return false;

			if (x < 0) return neighbor->IsBlockSolid(CHUNK_SIZE - 1, y, z);
			if (x >= (int)CHUNK_SIZE) return neighbor->IsBlockSolid(0, y, z);
			if (z < 0) return neighbor->IsBlockSolid(x, y, CHUNK_SIZE - 1);
			if (z >= (int)CHUNK_SIZE) return neighbor->IsBlockSolid(x, y, 0);
			return false;
		}

		return chunkData[GetIndex(x, y, z)].IsSolid();
	}

	void CreateCubeModel(const Vec3& worldPosition, const Block& block, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
		for (unsigned int f = 0; f < 6; f++) { // loop through each face
			const Chunk* neighbor = (f < 4) ? neighbors[f] : nullptr;
			Face face = Block::cubeFaces[f];

			Vec3 facePos = worldPosition + face.normal;

			// Render Faces if next to Air
			if (IsBlockSolid(facePos.x, facePos.y, facePos.z, neighbor)) continue;
			
			Mesh::CreatePlane(vertices, indices, face.normal, face.up, worldPosition + face.normal * 0.5, 1.0f, 1.0f, block.GetTexture(f));
		}
	}

	void CreateModel(const Vec3& worldPosition, const Block& block, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
		switch (block.GetModel())
		{
		case BlockModel::Cube: {
			CreateCubeModel(worldPosition, block, vertices, indices);
			break;
		}
		default:
			break;
		}
	}

	void UpdateMeshData(MeshManager* meshManager) {
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (unsigned int i = 0; i < DATA_SIZE; i++) {
			const Block& block = chunkData[i];
			if (block.GetType() == BlockType::Air) continue;
			
			Vec3 worldPos {
				float((i / CHUNK_HEIGHT) % CHUNK_SIZE),
				float(i % CHUNK_HEIGHT),
				float(i / (CHUNK_HEIGHT * CHUNK_SIZE))
			};
			
			CreateModel(worldPos, block, vertices, indices);
		}

		meshManager->AddDeferred(name, vertices, indices);
	}

	std::string GetName() const {
		return name;
	}

	GameObject GetGameObject(MeshManager* meshManager) {
		return { name, worldPosition, 1.0f, Block::textureList };
	}
};

struct ChunkCoord {
	int x = 0, z = 0;

	bool operator==(const ChunkCoord&) const = default;
};

template <>
struct std::hash<ChunkCoord> {
	size_t operator()(const ChunkCoord& coord) const {
		return ((size_t)(unsigned)coord.x) ^ ((size_t)(unsigned)coord.z << 12);
	}
};

class ChunkGenerator {
private:
	double heightMap;

	std::unordered_map<ChunkCoord, Chunk> chunks;

public:
	std::deque<Chunk*> chunkQueue;
	std::unordered_set<Chunk*> queuedChunks;

	void Init(Core* core, Renderer* renderer) {
		renderer->LoadTextures(core, Block::textureList);
	}

	void AddChunkToQueue(Chunk* chunk) {
		if (queuedChunks.contains(chunk)) return;

		chunkQueue.push_back(chunk);
		queuedChunks.emplace(chunk);
	}

	// Returns nullptr if this chunk was already generated (so it is only ever queued once)
	Chunk* GenerateChunk(int chunkX, int chunkZ) {
		ChunkCoord chunkCoord = { chunkX, chunkZ };

		auto [iteration, inserted] = chunks.try_emplace(chunkCoord);
		if (!inserted) return nullptr;

		Chunk& chunk = iteration->second;
		chunk.InitChunk(chunkX, chunkZ);

		for (unsigned int i = 0; i < 4; i++) {
			Vec3 neighborOffset = Block::cubeFaces[i].normal;
			ChunkCoord neighborChunkCoord = { chunkCoord.x + (int)neighborOffset.x, chunkCoord.z + (int)neighborOffset.z };
			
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