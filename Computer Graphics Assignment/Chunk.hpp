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

	void SetBlock(const int x, const int y, const int z, const BlockType blockID) {
		if (x < 0 || y < 0 || z < 0 || x >= (int)CHUNK_SIZE || y >= (int)CHUNK_HEIGHT || z >= (int)CHUNK_SIZE) {
			std::string message = "Chunk Data Position: " + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + " out of bounds";
			MessageBoxA(nullptr, message.c_str(), "Set Block in Chunk Error", 0);
			return;
		}

		chunkData[GetIndex(x, y, z)].Init(blockID);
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
			if (IsBlockSolid((int)facePos.x, (int)facePos.y, (int)facePos.z, neighbor)) continue;
			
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
				neighbors[1]->AddCollisionBox(CHUNK_SIZE - 1, y, z, collisionBoxes, blockPositions);
				return;
			}
			if (z >= (int)CHUNK_SIZE && neighbors[0] != nullptr) {
				neighbors[0]->AddCollisionBox(0, y, z, collisionBoxes, blockPositions);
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
		int x = (int)chunkPos.x;
		int y = (int)chunkPos.y;
		int z = (int)chunkPos.z;

		for (int offsetX = -1; offsetX <= 1; offsetX++) {
			for (int offsetZ = -1; offsetZ <= 1; offsetZ++) {
				AddCollisionBox(x + offsetX, y - 1, z + offsetZ, collisionBoxes, blockPositions);
			}
		}
	}

	void GetCollisionBoxes(const Vec3 chunkPos, std::queue<CollisionBox>& collisionBoxes, std::queue<Vec3>& blockPositions) const {
		int x = (int)chunkPos.x;
		int y = (int)chunkPos.y;
		int z = (int)chunkPos.z;

		for (int offsetX = -1; offsetX <= 1; offsetX++) {
			for (int offsetY = -1; offsetY <= 2; offsetY++) {
				for (int offsetZ = -1; offsetZ <= 1; offsetZ++) {
					AddCollisionBox(x + offsetX, y + offsetY, z + offsetZ, collisionBoxes, blockPositions);
				}
			}
		}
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
	int chunkRenderDistance = 12;

	std::unordered_map<ChunkCoord, Chunk> chunks;

	std::thread worldGenThread;
	std::thread chunkCreateThread;

	std::atomic<bool> threadKill = false;
	std::deque<Chunk*> chunkQueue;
	std::unordered_set<Chunk*> queuedChunks;
	std::mutex chunkMutex;
	std::condition_variable chunkCV;

	Player* player = nullptr;
public:
	std::unordered_set<std::string> chunkGameObjectNames;
	std::vector<GameObject> chunkGameObjects;

	void CreateChunkMesh(MeshManager* meshManager) {
		while (!threadKill) {
			std::unique_lock<std::mutex> lock(chunkMutex);
			chunkCV.wait(lock, [&] { return !chunkQueue.empty(); });

			if (threadKill) return; // Allows game closing when loop still running

			Chunk* chunk = chunkQueue.front();
			chunkQueue.pop_front();
			queuedChunks.erase(chunk);

			chunk->UpdateMeshData(meshManager);
			auto it = chunkGameObjectNames.find(chunk->GetName());
			if (it == chunkGameObjectNames.end()) {
				chunkGameObjects.push_back(chunk->GetGameObject(meshManager));
				chunkGameObjectNames.emplace(chunk->GetName());
			}
		}
	}

	void GenerateChunk(int chunkX, int chunkZ) {
		ChunkCoord chunkCoord = { chunkX, chunkZ };

		auto [iteration, inserted] = chunks.try_emplace(chunkCoord);
		if (!inserted) return;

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
		return;
	}

	void GenerateChunkFromPos(int chunkPosX, int chunkPosZ) {
		for (int i = 0; i < chunkRenderDistance; i++) {
			for (int x = chunkPosX - i; x <= chunkPosX + i; x++) {
				for (int z = chunkPosZ - i; z <= chunkPosZ + i; z++) {
					if (threadKill) return; // Allows game closing when loop still running

					auto playerChunkPos = player->GetPlayerChunkCoord();
					if (playerChunkPos.first != chunkPosX || playerChunkPos.second != chunkPosZ)
						return;

					if (x * x + z * z > chunkRenderDistance * chunkRenderDistance) continue;

					std::lock_guard<std::mutex> lock(chunkMutex);
					GenerateChunk(x, z);
					chunkCV.notify_one();
				}
			}
		}
	}

	void GenerateWorld() {
		bool hasGenerated = false;
		auto chunkPos = player->GetPlayerChunkCoord();

		while (!threadKill) {
			if (hasGenerated && chunkPos == player->GetPlayerChunkCoord()) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				continue;
			}

			hasGenerated = true;
			chunkPos = player->GetPlayerChunkCoord();
			GenerateChunkFromPos(chunkPos.first, chunkPos.second);

			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
	}

	bool HitsGround(PhysicsEngine* physicsEngine, Vec3 velocity) {
		auto playerChunkCoord = player->GetPlayerChunkCoord();
		ChunkCoord chunkCoord{ playerChunkCoord.first, playerChunkCoord.second };

		auto it = chunks.find(chunkCoord);
		if (it == chunks.end()) return true; // just so we don't fall off the edge of the world


		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		Vec3 chunkPos = player->GetPlayerChunkPos(Chunk::CHUNK_SIZE);

		it->second.GetCollisionBoxes(chunkPos, collisionBoxes, blockPositions);

		PhysicsBody* playerBody = player->GetPhysicsBody(physicsEngine);

		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			CollisionBox collisionBox = collisionBoxes.front();
			Vec3 blockPos = blockPositions.front();

			if (physicsEngine->CheckCollision(playerBody->position + velocity, blockPos, playerBody->collisionBox, collisionBox))
				return true;

			collisionBoxes.pop();
			blockPositions.pop();
		}
		return false;
	}

	void UpdatePlayerCollision(PhysicsEngine* physicsEngine, Vec3& velocity) {
		auto playerChunkCoord = player->GetPlayerChunkCoord();
		ChunkCoord chunkCoord { playerChunkCoord.first, playerChunkCoord.second };

		auto it = chunks.find(chunkCoord);
		if (it == chunks.end()) return;


		std::queue<CollisionBox> collisionBoxes;
		std::queue<Vec3> blockPositions;

		Vec3 chunkPos = player->GetPlayerChunkPos(Chunk::CHUNK_SIZE);

		it->second.GetCollisionBoxes(chunkPos, collisionBoxes, blockPositions);

		PhysicsBody* playerBody = player->GetPhysicsBody(physicsEngine);

		while (!(collisionBoxes.empty() || blockPositions.empty())) {
			CollisionBox collisionBox = collisionBoxes.front();
			Vec3 blockPos = blockPositions.front();

			physicsEngine->CheckCollision(playerBody->position, blockPos, playerBody->collisionBox, collisionBox, &velocity);

			collisionBoxes.pop();
			blockPositions.pop();
		}
	}

	void Init(Core* core, Renderer* renderer, MeshManager* meshManager, Player* player_) {
		player = player_;

		renderer->LoadTextures(core, Block::textureList);

		worldGenThread = std::thread(&ChunkGenerator::GenerateWorld, this);
		chunkCreateThread = std::thread(&ChunkGenerator::CreateChunkMesh, this, meshManager);
	}

	void WaitForThreads() {
		threadKill = true;

		worldGenThread.join();
		chunkCreateThread.join();
	}

	void AddChunkToQueue(Chunk* chunk) {
		if (queuedChunks.contains(chunk)) return;

		chunkQueue.push_back(chunk);
		queuedChunks.emplace(chunk);
	}
};