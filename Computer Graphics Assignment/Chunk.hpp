#pragma once

#include "Boiler/Math.h"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Boiler/CollisionBox.hpp"
#include "Block.hpp"

#define DB_PERLIN_IMPL
#include "Boiler/db_perlin.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>
#include <set>
#include <map>
#include <queue>
#include <cstring>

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
	std::atomic<bool> initialized{ false };

private:
	Block chunkData[DATA_SIZE] = {};

	std::string name = "CHUNK";
	Vec3 worldPosition;

public:
	const Block& GetBlockData(unsigned int index) const {
		return chunkData[index];
	}

	void InitChunk(int chunkX, int chunkZ, const Block* data) {
		name = "Chunk_" +
			std::to_string((int)chunkX) + "_" +
			std::to_string((int)chunkZ);

		worldPosition = Vec3{ (float)chunkX, 0, (float)chunkZ } * CHUNK_SIZE;

		memcpy(chunkData, data, sizeof(chunkData));
		initialized = true;
	}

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

		initialized = true;
	}

	int GetIndex(const int x, const int y, const int z) const {
		return y + CHUNK_HEIGHT * (x + CHUNK_SIZE * z);
	}

	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		if (x < 0 || y < 0 || z < 0 || x >= (int)CHUNK_SIZE || y >= (int)CHUNK_HEIGHT || z >= (int)CHUNK_SIZE) {
			std::string message = "Chunk Data Position: " + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData[GetIndex(x, y, z)].Init(blockID);
	}

	bool CanRenderFace(const int x, const int y, const int z, const BlockType blockType) const {
		if (y < 0 || y >= (int)CHUNK_HEIGHT)
			return true;

		if (x < 0 || z < 0 || x >= (int)CHUNK_SIZE || z >= (int)CHUNK_SIZE) {
			if (x < 0 && neighbors[3] != nullptr) {
				return neighbors[3]->CanRenderFace(CHUNK_SIZE - 1, y, z, blockType);
			}
			if (x >= (int)CHUNK_SIZE && neighbors[2] != nullptr) {
				return neighbors[2]->CanRenderFace(0, y, z, blockType);
			}
			if (z < 0 && neighbors[1] != nullptr) {
				return neighbors[1]->CanRenderFace(x, y, CHUNK_SIZE - 1, blockType);
			}
			if (z >= (int)CHUNK_SIZE && neighbors[0] != nullptr) {
				return neighbors[0]->CanRenderFace(x, y, 0, blockType);
			}

			return true;
		}

		Block block = chunkData[GetIndex(x, y, z)];

		return !block.IsSolid() || (block.IsTransparent() && block.GetType() != blockType);
	}

	bool IsBlockSolid(const int x, const int y, const int z, const Chunk* neighbor = nullptr) const {
		if (y < 0 || y >= (int)CHUNK_HEIGHT)
			return false;


		if (x < 0 || z < 0 || x >= (int)CHUNK_SIZE || z >= (int)CHUNK_SIZE) {
			if (x < 0 && neighbors[3] != nullptr) {
				return neighbors[3]->IsBlockSolid(CHUNK_SIZE - 1, y, z);
			}
			if (x >= (int)CHUNK_SIZE && neighbors[2] != nullptr) {
				return neighbors[2]->IsBlockSolid(0, y, z);
			}
			if (z < 0 && neighbors[1] != nullptr) {
				return neighbors[1]->IsBlockSolid(x, y, CHUNK_SIZE - 1);
			}
			if (z >= (int)CHUNK_SIZE && neighbors[0] != nullptr) {
				return neighbors[0]->IsBlockSolid(x, y, 0);
			}

			return false;
		}

		return chunkData[GetIndex(x, y, z)].IsSolid();
	}

	void CreateCubeModel(const Vec3& worldPosition, const Block& block, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
		for (unsigned int f = 0; f < 6; f++) { // loop through each face
			Face face = Block::cubeFaces[f];

			Vec3 facePos = worldPosition + face.normal;
			facePos = facePos.Floor();

			// Render Faces if next to Air
			if (!CanRenderFace((int)facePos.x, (int)facePos.y, (int)facePos.z, block.GetType())) continue;
			
			Mesh::CreatePlane(vertices, indices, face.normal, face.up, worldPosition + Vec3(0.5f, 0.5f, 0.5f) + face.normal * 0.5, 1.0f, 1.0f, block.GetTexture(f));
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

	void UpdateMeshData(MeshManager* meshManager, Core* core = nullptr) {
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

		if (core != nullptr) meshManager->Add(core, name, vertices, indices);
		else meshManager->AddDeferred(name, vertices, indices);
	}

	std::string GetName() const {
		return name;
	}

	GameObject GetGameObject() {
		return { name, worldPosition, 1.0f, 0.0f, Block::textureList, Block::normalTextureList };
	}

	void AddCollisionBox(const int x, const int y, const int z, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const {
		if (y < 0 || y >= (int)CHUNK_HEIGHT)
			return;

		if (x < 0 || z < 0 || x >= (int)CHUNK_SIZE || z >= (int)CHUNK_SIZE) {
			if (x < 0 && neighbors[3] != nullptr) {
				neighbors[3]->AddCollisionBox(CHUNK_SIZE - 1, y, z, collisionBoxes, blockPositions);
				return;
			}
			if (x >= (int)CHUNK_SIZE && neighbors[2] != nullptr) {
				neighbors[2]->AddCollisionBox(0, y, z, collisionBoxes, blockPositions);
				return;
			}
			if (z < 0 && neighbors[1] != nullptr) {
				neighbors[1]->AddCollisionBox(x, y, CHUNK_SIZE - 1, collisionBoxes, blockPositions);
				return;
			}
			if (z >= (int)CHUNK_SIZE && neighbors[0] != nullptr) {
				neighbors[0]->AddCollisionBox(x, y, 0, collisionBoxes, blockPositions);
				return;
			}

			return;
		}

		Block block = chunkData[GetIndex(x, y, z)];
		if (!block.IsSolid())
			return;

		const Vec3 blockPos = worldPosition + Vec3((float)x, (float)y, (float)z);

		for (const CollisionBox& collisionBox : block.GetCollisionBoxes()) {
			collisionBoxes.push(collisionBox);
			blockPositions.push(blockPos);
		}
	}

	void GetGroundCollisionBoxes(const Vec3 chunkPos, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const {
		int x = (int)std::floor(chunkPos.x);
		int y = (int)std::floor(chunkPos.y);
		int z = (int)std::floor(chunkPos.z);

		for (int offsetX = -1; offsetX <= 1; offsetX++) {
			for (int offsetZ = -1; offsetZ <= 1; offsetZ++) {
				AddCollisionBox(x + offsetX, y - 1, z + offsetZ, collisionBoxes, blockPositions);
			}
		}
	}

	void GetCollisionBoxes(const Vec3 chunkPos, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const {
		int x = (int)std::floor(chunkPos.x);
		int y = (int)std::floor(chunkPos.y);
		int z = (int)std::floor(chunkPos.z);

		for (int offsetX = -1; offsetX <= 1; offsetX++) {
			for (int offsetY = -1; offsetY <= 2; offsetY++) {
				for (int offsetZ = -1; offsetZ <= 1; offsetZ++) {
					AddCollisionBox(x + offsetX, y + offsetY, z + offsetZ, collisionBoxes, blockPositions);
				}
			}
		}
	}

	bool BreakBlockAtChunkPos(const Vec3& chunkPos) {
		int x = (int)std::floor(chunkPos.x);
		int y = (int)std::floor(chunkPos.y);
		int z = (int)std::floor(chunkPos.z);

		if (x < 0 || y < 0 || z < 0 || x >= (int)CHUNK_SIZE || y >= (int)CHUNK_HEIGHT || z >= (int)CHUNK_SIZE)
			return false;

		Block& block = chunkData[GetIndex(x, y, z)];
		if (block.GetType() == BlockType::Air) return false;

		block.Init(BlockType::Air);
		return true;
	}

	bool PlaceBlockAtChunkPos(const Vec3& chunkPos) {
		int x = (int)std::floor(chunkPos.x);
		int y = (int)std::floor(chunkPos.y);
		int z = (int)std::floor(chunkPos.z);

		if (x < 0 || y < 0 || z < 0 || x >= (int)CHUNK_SIZE || y >= (int)CHUNK_HEIGHT || z >= (int)CHUNK_SIZE)
			return false;

		Block& block = chunkData[GetIndex(x, y, z)];
		block.Init(BlockType::Glass);
		return true;
	}

	Vec3 GetChunkWorldPosition() const {
		return worldPosition;
	}

	void UnlinkNeighbors() {
		for (unsigned int i = 0; i < 4; i++) {
			if (neighbors[i] == nullptr) continue;

			neighbors[i]->neighbors[i ^ 1] = nullptr;
			neighbors[i] = nullptr;
		}
	}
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

	Vec3 GetChunkPos(const Vec3& worldPosition, const ChunkCoord& chunkCoord) const {
		Vec3 chunkPos = worldPosition.Floor();
		chunkPos.x -= (float)chunkCoord.x * (float)Chunk::CHUNK_SIZE;
		chunkPos.z -= (float)chunkCoord.z * (float)Chunk::CHUNK_SIZE;

		return chunkPos;
	}

	ChunkCoord GetChunkCoord(const Vec3& worldPosition) const {
		return ChunkCoord{
			(int)std::floor(worldPosition.x / (float)Chunk::CHUNK_SIZE),
			(int)std::floor(worldPosition.z / (float)Chunk::CHUNK_SIZE)
		};
	}

	Chunk* GetChunk(const ChunkCoord& chunkCoord) {
		auto it_chunk = chunks.find(chunkCoord);
		if (it_chunk == chunks.end()) return nullptr;

		return &it_chunk->second;
	}

	void RemeshChunk(Core* core, MeshManager* meshManager, Chunk* chunk) {
		if (chunk == nullptr) return;

		if (meshManager->HasDeferred(chunk->GetName())) chunk->UpdateMeshData(meshManager);
		else chunk->UpdateMeshData(meshManager, core);
	}

	void BreakBlockAtPosition(Core* core, MeshManager* meshManager, const Vec3& worldPosition) {
		ChunkCoord chunkCoord = GetChunkCoord(worldPosition);
		Chunk* chunk = GetChunk(chunkCoord);
		if (chunk == nullptr) return;

		Vec3 chunkPos = GetChunkPos(worldPosition, chunkCoord);
		chunkPos = chunkPos.Floor();

		if (!chunk->BreakBlockAtChunkPos(chunkPos)) return;
		dirtyChunks.emplace(chunkCoord);
		RemeshChunk(core, meshManager, chunk);

		if (chunkPos.x == 0) RemeshChunk(core, meshManager, chunk->neighbors[3]);
		if (chunkPos.x >= (int)Chunk::CHUNK_SIZE - 1) RemeshChunk(core, meshManager, chunk->neighbors[2]);

		if (chunkPos.z == 0) RemeshChunk(core, meshManager, chunk->neighbors[1]);
		if (chunkPos.z >= (int)Chunk::CHUNK_SIZE - 1) RemeshChunk(core, meshManager, chunk->neighbors[0]);

		return;
	}

	void PlaceBlockAtPosition(Core* core, MeshManager* meshManager, const Vec3& worldPos, const Vec3& normal) {
		Vec3 blockWorldPos = worldPos + normal;

		ChunkCoord chunkCoord = GetChunkCoord(blockWorldPos);
		Chunk* chunk = GetChunk(chunkCoord);
		if (chunk == nullptr) return;

		Vec3 chunkPos = GetChunkPos(blockWorldPos, chunkCoord);
		chunkPos = chunkPos.Floor();

		if (!chunk->PlaceBlockAtChunkPos(chunkPos)) return;
		dirtyChunks.emplace(chunkCoord);
		RemeshChunk(core, meshManager, chunk);

		if (chunkPos.x == 0) RemeshChunk(core, meshManager, chunk->neighbors[3]);
		if (chunkPos.x >= (int)Chunk::CHUNK_SIZE - 1) RemeshChunk(core, meshManager, chunk->neighbors[2]);

		if (chunkPos.z == 0) RemeshChunk(core, meshManager, chunk->neighbors[1]);
		if (chunkPos.z >= (int)Chunk::CHUNK_SIZE - 1) RemeshChunk(core, meshManager, chunk->neighbors[0]);

		return;
	}

	bool BreakBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance) {
		Vec3 rayPosition = rayStartPosition;
		Vec3 blockPos, normal;

		if (RayCast(rayStartPosition, rayDirection, distance, &blockPos, &normal)) {
			BreakBlockAtPosition(core, meshManager, blockPos);
			return true;
		}
		return false;
	}

	bool PlaceBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance) {
		Vec3 rayPosition = rayStartPosition;
		Vec3 blockPos, normal;

		if (RayCast(rayStartPosition, rayDirection, distance, &blockPos, &normal)) {
			PlaceBlockAtPosition(core, meshManager, blockPos, normal);
			return true;
		}
		return false;
	}

	bool IsBlockSolid(const Vec3 worldPos) {
		ChunkCoord chunkCoord = GetChunkCoord(worldPos);
		Chunk* chunk = GetChunk(chunkCoord);
		Vec3 chunkPos = GetChunkPos(worldPos, chunkCoord);

		if (chunk == nullptr) return false;

		return chunk->IsBlockSolid((int)chunkPos.x, (int)chunkPos.y, (int)chunkPos.z);
	}

	// Amanatides & Woo 3D DDA
	bool RayCast(const Vec3& origin, const Vec3& direction, unsigned int maxDistance, Vec3* blockPos = nullptr, Vec3* normal = nullptr) {
		Vec3 rayDirection = direction.Normalize();
		Vec3 rayBlockPosition = origin.Floor();

		Vec3 rayStep = {};
		Vec3 rayLength = {};
		Vec3 rayDelta = {};

		// Setup RayCast per axis
		for (unsigned int i = 0; i < 3; i++) {
			if (rayDirection.v[i] < 0.0f) {
				rayStep.v[i] = -1.0f;
				rayLength.v[i] = (origin.v[i] - rayBlockPosition.v[i]) / -rayDirection.v[i];
				rayDelta.v[i] = 1.0f / -rayDirection.v[i];

			}
			else {
				rayStep.v[i] = 1.0f;
				rayLength.v[i] = (rayBlockPosition.v[i] + 1.0f - origin.v[i]) / rayDirection.v[i];
				rayDelta.v[i] = 1.0f / rayDirection.v[i];
			}
		}

		float distance = 0.0f;

		while (distance < maxDistance) {
			// Get shortest length
			unsigned int axis = 0;
			if (rayLength.v[axis] > rayLength.y) axis = 1;
			if (rayLength.v[axis] > rayLength.z) axis = 2;

			distance = rayLength.v[axis];
			rayBlockPosition.v[axis] += rayStep.v[axis];
			rayLength.v[axis] += rayDelta.v[axis];

			if (normal != nullptr) {
				*normal = { 0.0f };
				normal->v[axis] = -rayStep.v[axis];
			}
			
			if (blockPos != nullptr) {
				*blockPos = rayBlockPosition;
			}
			
			if (IsBlockSolid(rayBlockPosition)) return true;
		}

		return false;
	}
};