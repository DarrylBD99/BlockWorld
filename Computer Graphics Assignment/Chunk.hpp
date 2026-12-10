#pragma once

#include "Boiler/Math.h"
#include "Boiler/Mesh.hpp"
#include "Boiler/Renderer.hpp"
#include "Block.hpp"
#include "Player.hpp"

#define DB_PERLIN_IMPL
#include "Boiler/db_perlin.hpp"

#include <d3d12.h>
#include <vector>
#include <cmath>
#include <string>
#include <deque>
#include <unordered_set>
#include <atomic>
#include <queue>

#include <fstream>
#include <filesystem>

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
	const Block& GetBlockData(unsigned int index) const {
		return chunkData[index];
	}

	void InitChunk(int chunkX, int chunkZ, const Block* data) {
		name = "Chunk_" +
			std::to_string((int)chunkX) + "_" +
			std::to_string((int)chunkZ);

		worldPosition = Vec3{ (float)chunkX, 0, (float)chunkZ } * CHUNK_SIZE;

		memcpy(chunkData, data, sizeof(chunkData));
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
		return { name, worldPosition, 1.0f, Block::textureList, Block::normalTextureList };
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

class ChunkGenerator {
private:
	static constexpr unsigned int chunkRenderDistance = 8;
	static constexpr unsigned int chunkUnloadDistance = 10;
	static constexpr unsigned int chunkDiskDistance = 12;

	static constexpr std::string_view chunkDiskFolder = "World/";
	static constexpr std::string_view chunkDiskFilename = "World/Chunk_{}_{}.bin";

	std::unordered_map<ChunkCoord, Chunk> processedChunks;
	std::unordered_set<ChunkCoord> cachedChunks;
	std::unordered_set<ChunkCoord> dirtyChunks;

	std::thread worldGenThread;
	std::thread chunkCreateThread;
	std::thread chunkUnloadThread;

	std::atomic<bool> threadKill = false;
	std::deque<Chunk*> chunkQueue;
	std::unordered_set<Chunk*> queuedChunks;
	std::mutex chunkMutex;
	std::condition_variable chunkCV;

public:
	std::unordered_set<ChunkCoord> activeChunks;

	void RemeshChunk(Core* core, MeshManager* meshManager, Chunk* chunk) {
		if (chunk == nullptr) return;

		if (meshManager->HasDeferred(chunk->GetName())) chunk->UpdateMeshData(meshManager);
		else chunk->UpdateMeshData(meshManager, core);
	}

	bool LoadChunkFromCache(const ChunkCoord& chunkCoord) {
		auto it = cachedChunks.find(chunkCoord);
		if (it == cachedChunks.end()) return false;

		activeChunks.emplace(chunkCoord);
		cachedChunks.erase(it);

		return true;
	}

	void CreateChunkMesh(MeshManager* meshManager) {
		while (!threadKill) {
			std::unique_lock<std::mutex> lock(chunkMutex);
			chunkCV.wait(lock, [&] { return !chunkQueue.empty() || threadKill; });

			if (threadKill) return; // Allows game closing when loop still running

			Chunk* chunk = chunkQueue.front();
			chunkQueue.pop_front();
			queuedChunks.erase(chunk);

			ChunkCoord chunkCoord = GetChunkCoord(chunk->GetChunkWorldPosition());

			chunk->UpdateMeshData(meshManager);
			activeChunks.emplace(chunkCoord);
		}
	}

	void GenerateChunk(int chunkX, int chunkZ) {
		ChunkCoord chunkCoord = { chunkX, chunkZ };

		if (LoadChunkFromCache(chunkCoord)) return;


		auto [it_chunk, inserted] = processedChunks.try_emplace(chunkCoord);
		if (!inserted) return;

		Chunk& chunk = it_chunk->second;

		if (!LoadChunkFromDisk(chunkCoord, &chunk)) {
			chunk.InitChunk(chunkX, chunkZ);
		}

		for (unsigned int i = 0; i < 4; i++) {
			Vec3 neighborOffset = Block::cubeFaces[i].normal;
			ChunkCoord neighborChunkCoord = { chunkCoord.x + (int)neighborOffset.x, chunkCoord.z + (int)neighborOffset.z };

			auto it = processedChunks.find(neighborChunkCoord);
			if (it == processedChunks.end()) continue;

			Chunk* neighbor = &it->second;
			chunk.neighbors[i] = neighbor;

			neighbor->neighbors[i ^ 1] = &chunk;

			AddChunkToQueue(neighbor);
		}

		AddChunkToQueue(&chunk);
		return;
	}

	void GenerateChunkFromPos(const Player* player, int chunkPosX, int chunkPosZ) {
		for (int i = 0; i < chunkRenderDistance; i++) {
			for (int x = chunkPosX - i; x <= chunkPosX + i; x++) {
				for (int z = chunkPosZ - i; z <= chunkPosZ + i; z++) {
					if (threadKill) return; // Allows game closing when loop still running

					ChunkCoord playerChunkPos = GetChunkCoord(player->GetWorldPosition());
					if (playerChunkPos.x != chunkPosX || playerChunkPos.z != chunkPosZ)
						return;

					if (!playerChunkPos.IsWithinDistance(x, z, chunkRenderDistance)) continue;

					std::lock_guard<std::mutex> lock(chunkMutex);
					GenerateChunk(x, z);
					chunkCV.notify_one();
				}
			}
		}
	}

	void GenerateWorld(const Player* player) {
		bool hasGenerated = false;
		ChunkCoord chunkPos = GetChunkCoord(player->GetWorldPosition());

		while (!threadKill) {
			if (hasGenerated && chunkPos == GetChunkCoord(player->GetWorldPosition())) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				continue;
			}

			hasGenerated = true;
			chunkPos = GetChunkCoord(player->GetWorldPosition());
			GenerateChunkFromPos(player, chunkPos.x, chunkPos.z);

			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
	}

	bool LoadChunkFromDisk(ChunkCoord chunkCoord, Chunk* chunk) {
		std::string dir = std::format(chunkDiskFilename, chunkCoord.x, chunkCoord.z);

		std::ifstream chunkDataFile(dir, std::ios::binary);
		if (!chunkDataFile) return false;

		std::vector<Block> data(Chunk::DATA_SIZE);

		chunkDataFile.read(reinterpret_cast<char*>(data.data()), sizeof(Block) * Chunk::DATA_SIZE);

		chunkDataFile.close();

		chunk->InitChunk(chunkCoord.x, chunkCoord.z, data.data());

		return true;
	}

	bool SaveChunkToDisk(ChunkCoord chunkCoord) {
		auto it = processedChunks.find(chunkCoord);
		if (it == processedChunks.end()) return false;

		Chunk& chunk = it->second;

		std::filesystem::create_directories(chunkDiskFolder);

		std::string dir = std::format(chunkDiskFilename, chunkCoord.x, chunkCoord.z);

		std::ofstream chunkDataFile(dir, std::ios::binary);
		if (!chunkDataFile) return false;

		chunkDataFile.write(reinterpret_cast<const char*>(&chunk.GetBlockData(0)), sizeof(Block) * Chunk::DATA_SIZE);
		
		chunkDataFile.close();

		return true;
	}

	void UnloadChunk(const ChunkCoord& coord) {
		auto it = activeChunks.find(coord);
		if (it == activeChunks.end()) return;

		activeChunks.erase(it);
	}

	void UnloadDistanceChunks(const Player* player, MeshManager* meshManager) {
		ChunkCoord playerChunkPos = GetChunkCoord(player->GetWorldPosition());

		while (!threadKill) {
			ChunkCoord currentPlayerChunk = GetChunkCoord(player->GetWorldPosition());

			if (playerChunkPos == currentPlayerChunk) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				continue;
			}

			playerChunkPos = currentPlayerChunk;
			
			{
				std::lock_guard<std::mutex> lock(chunkMutex);

				// Store chunks to cache
				for (auto it = activeChunks.begin(); it != activeChunks.end();) {
					if (!playerChunkPos.IsWithinDistance(*it, chunkUnloadDistance)) {
						cachedChunks.emplace(*it);
						it = activeChunks.erase(it);
					} else it++;
				}

				// Store chunks in cache to disk if too far
				for (auto it = cachedChunks.begin(); it != cachedChunks.end();) {
					if (!playerChunkPos.IsWithinDistance(*it, chunkDiskDistance)) {
						if (dirtyChunks.find(*it) == dirtyChunks.end()) {
							it++;
							continue;
						}

						if (!SaveChunkToDisk(*it)) {
							it++;
							continue;
						}

						Chunk* chunk = &processedChunks.at(*it);

						meshManager->ReleaseDeferred(chunk->GetName());

						chunk->UnlinkNeighbors();
						processedChunks.erase(*it);
						dirtyChunks.erase(*it);
						it = cachedChunks.erase(it);
					} else it++;
				}
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
	}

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
		auto it_chunk = processedChunks.find(chunkCoord);
		if (it_chunk == processedChunks.end()) return nullptr;

		return &it_chunk->second;
	}

	bool GetCollisions(const Vec3& worldPosition, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) {
		ChunkCoord chunkCoord = GetChunkCoord(worldPosition);
		Chunk* chunk = GetChunk(chunkCoord);
		if (chunk == nullptr) return false;

		chunk->GetCollisionBoxes(GetChunkPos(worldPosition, chunkCoord), collisionBoxes, blockPositions);
		return !(collisionBoxes.empty() || blockPositions.empty());
	}

	bool IsColliding(PhysicsEngine* physicsEngine, const Vec3& worldPosition, const PhysicsBody* physicsBody, Vec3 velocity) {
		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		if (!GetCollisions(worldPosition, collisionBoxes, blockPositions)) return false;
		
		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			CollisionBox collisionBox = collisionBoxes.front();
			Vec3 blockPos = blockPositions.front();

			if (physicsEngine->CheckCollision(physicsBody->position + velocity, blockPos, physicsBody->collisionBox, collisionBox))
				return true;

			collisionBoxes.pop();
			blockPositions.pop();
		}
		return false;
	}

	void UpdateCollision(PhysicsEngine* physicsEngine, const Vec3& worldPosition, const PhysicsBody* physicsBody, Vec3& velocity) {
		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		if (!GetCollisions(worldPosition, collisionBoxes, blockPositions)) return;

		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			CollisionBox collisionBox = collisionBoxes.front();
			Vec3 blockPos = blockPositions.front();

			physicsEngine->CheckCollision(physicsBody->position, blockPos, physicsBody->collisionBox, collisionBox, &velocity);

			collisionBoxes.pop();
			blockPositions.pop();
		}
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

	bool BreakBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance = 5) {
		Vec3 rayPosition = rayStartPosition;
		Vec3 blockPos, normal;

		if (RayCast(rayStartPosition, rayDirection, distance, blockPos, normal)) {
			BreakBlockAtPosition(core, meshManager, blockPos);
			return true;
		}
		return false;
	}

	bool PlaceBlock(Core* core, MeshManager* meshManager, const Vec3& rayStartPosition, const Vec3 rayDirection, unsigned int distance = 5) {
		Vec3 rayPosition = rayStartPosition;
		Vec3 blockPos, normal;

		if (RayCast(rayStartPosition, rayDirection, distance, blockPos, normal)) {
			PlaceBlockAtPosition(core, meshManager, blockPos, normal);
			return true;
		}
		return false;
	}

	bool IsBlockSolid(const Vec3 worldPos){
		ChunkCoord chunkCoord = GetChunkCoord(worldPos);
		Chunk* chunk = GetChunk(chunkCoord);
		Vec3 chunkPos = GetChunkPos(worldPos, chunkCoord);

		return chunk->IsBlockSolid((int)chunkPos.x, (int)chunkPos.y, (int)chunkPos.z);
	}
	
	// Amanatides & Woo 3D DDA
	bool RayCast(const Vec3& origin, const Vec3& direction, unsigned int maxDistance, Vec3& blockPos, Vec3& normal) {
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

			} else {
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

			normal = { 0.0f };
			normal.v[axis] = -rayStep.v[axis];
			blockPos = rayBlockPosition;

			if (IsBlockSolid(rayBlockPosition)) return true;
		}

		return false;
	}

	void Init(Core* core, Renderer* renderer, MeshManager* meshManager, Player* player) {
		renderer->LoadTextures(core, Block::textureList);
		renderer->LoadTextures(core, Block::normalTextureList);

		worldGenThread = std::thread(&ChunkGenerator::GenerateWorld, this, player);
		chunkCreateThread = std::thread(&ChunkGenerator::CreateChunkMesh, this, meshManager);
		chunkUnloadThread = std::thread(&ChunkGenerator::UnloadDistanceChunks, this, player, meshManager);
	}

	void WaitForThreads() {
		threadKill = true;
		chunkCV.notify_all();

		worldGenThread.join();
		chunkCreateThread.join();
		chunkUnloadThread.join();
	}

	void AddChunkToQueue(Chunk* chunk) {
		if (queuedChunks.contains(chunk)) return;

		chunkQueue.push_back(chunk);
		queuedChunks.emplace(chunk);
	}

	void DrawChunks(Core* core, Renderer* renderer, MeshManager* meshManager, const Matrix& viewProjection) {
		const unsigned int chunkCount = (unsigned int)activeChunks.size();
		std::vector<GameObject> chunkGameObjects;
		chunkGameObjects.reserve(chunkCount);

		for (const ChunkCoord& chunkCoord: activeChunks) {
			chunkGameObjects.push_back(processedChunks.at(chunkCoord).GetGameObject());
		}
		
		renderer->DrawStatic(core, meshManager, chunkGameObjects, viewProjection);
	}
};