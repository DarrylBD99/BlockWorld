#pragma once

#include "../Boiler/Mesh.hpp"
#include "../Boiler/Renderer.hpp"
#include "CollisionBox.hpp"
#include "Block.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>
#include <set>
#include <map>
#include <queue>
#include <cstring>
#include <atomic>

class Chunk {
public:
	static constexpr float NOISE_FREQUENCY = 0.01f;

	static constexpr unsigned int CHUNK_SIZE = 32;
	static constexpr unsigned int CHUNK_HEIGHT = 256;
	static constexpr unsigned int DATA_SIZE = CHUNK_SIZE * CHUNK_SIZE * CHUNK_HEIGHT;
	static constexpr unsigned int SURFACE_START = 200;
	static constexpr unsigned int SURFACE_HEIGHT = CHUNK_HEIGHT - SURFACE_START;

	static int GetSurfaceHeight(float worldX, float worldZ);
	std::vector<Chunk*> neighbors{ 4, nullptr };
	std::atomic<bool> initialized{ false };

private:
	Block chunkData[DATA_SIZE] = {};

	std::string name = "CHUNK";
	Vec3 worldPosition;

public:
	const Block& GetBlockData(unsigned int index) const;

	void InitChunk(int chunkX, int chunkZ, const Block* data);
	void InitChunk(int chunkX, int chunkZ);

	int GetIndex(const int x, const int y, const int z) const;
	void SetBlock(const int x, const int y, const int z, const BlockType blockID);

	bool CanRenderFace(const int x, const int y, const int z, const BlockType blockType) const;
	bool IsBlockSolid(const int x, const int y, const int z) const;
	
	void CreateCubeModel(const Vec3& worldPosition, const Block& block, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
	void CreateModel(const Vec3& worldPosition, const Block& block, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
	void UpdateMeshData(MeshManager* meshManager, Core* core = nullptr);

	std::string GetName() const;
	GameObject GetGameObject();

	void AddCollisionBox(const int x, const int y, const int z, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const;
	void GetGroundCollisionBoxes(const Vec3 chunkPos, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const;	void GetCollisionBoxes(const Vec3 chunkPos, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const;

	bool BreakBlockAtChunkPos(const Vec3 & chunkPos);
	bool PlaceBlockAtChunkPos(const Vec3& chunkPos);
	
	Vec3 GetChunkWorldPosition() const;
	void UnlinkNeighbors();
};

struct ChunkCoord {
	int x = 0, z = 0;

	bool operator==(const ChunkCoord&) const = default;

	bool operator<(const ChunkCoord& other) const noexcept {
		if (x != other.x) return x < other.x;

		return z < other.z;
	}

	bool IsWithinDistance(const int targetX, const  int targetZ, const unsigned int distance) const {
		int dx = x - targetX;
		int dz = z - targetZ;

		return (dx * dx + dz * dz <= int(distance * distance));
	}

	bool IsWithinDistance(const ChunkCoord& target, const unsigned int distance) const {
		return IsWithinDistance(target.x, target.z, distance);
	}
};

template <>
struct std::hash<ChunkCoord> {
	size_t operator()(const ChunkCoord& coord) const {
		return ((size_t)(unsigned)coord.x) ^ ((size_t)(unsigned)coord.z << 12);
	}
};

class ChunkList {
public:
	std::map<ChunkCoord, Chunk> chunks;
	std::set<ChunkCoord> dirtyChunks;

	Vec3 GetChunkPos(const Vec3& worldPosition, const ChunkCoord& chunkCoord) const;
	ChunkCoord GetChunkCoord(const Vec3& worldPosition) const;
	Chunk* GetChunk(const ChunkCoord& chunkCoord);

	void RemeshChunk(Core* core, MeshManager* meshManager, Chunk* chunk);
	void BreakBlockAtPosition(Core* core, MeshManager* meshManager, const Vec3& worldPosition);
	void PlaceBlockAtPosition(Core* core, MeshManager* meshManager, const Vec3& worldPos, const Vec3& normal);

	//bool BreakBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance);
	//bool PlaceBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance);
	bool IsBlockSolid(const Vec3 worldPos);
	bool RayCast(const Vec3& origin, const Vec3& direction, unsigned int maxDistance, Vec3* blockPos = nullptr, Vec3* normal = nullptr);
};