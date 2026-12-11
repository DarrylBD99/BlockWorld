#pragma once

#include "Chunk.hpp"
#include "Player.hpp"

#include <vector>
#include <deque>
#include <unordered_set>
#include <atomic>
#include <queue>

#include <fstream>
#include <filesystem>

class ChunkGenerator {
private:
	static constexpr unsigned int chunkRenderDistance = 8;
	static constexpr unsigned int chunkUnloadDistance = 10;
	static constexpr unsigned int chunkDiskDistance = 12;

	static constexpr std::string_view chunkDiskFolder = "World/";
	static constexpr std::string_view chunkDiskFilename = "World/Chunk_{}_{}.bin";

	std::unordered_set<ChunkCoord> cachedChunks;

	std::thread worldGenThread;
	std::thread chunkCreateThread;
	std::thread chunkUnloadThread;

	std::atomic<bool> threadKill = false;
	std::deque<Chunk*> chunkQueue;
	std::unordered_set<Chunk*> queuedChunks;
	std::mutex chunkMutex;
	std::condition_variable chunkCV;

	ChunkList* chunkList;

public:
	std::unordered_set<ChunkCoord> activeChunks;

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

			ChunkCoord chunkCoord = chunkList->GetChunkCoord(chunk->GetChunkWorldPosition());

			chunk->UpdateMeshData(meshManager);
			activeChunks.emplace(chunkCoord);
		}
	}

	void GenerateChunk(int chunkX, int chunkZ) {
		ChunkCoord chunkCoord = { chunkX, chunkZ };

		if (LoadChunkFromCache(chunkCoord)) return;

		auto [it_chunk, inserted] = chunkList->chunks.try_emplace(chunkCoord);
		if (!inserted) return;

		Chunk& chunk = it_chunk->second;

		if (!LoadChunkFromDisk(chunkCoord, &chunk)) {
			chunk.InitChunk(chunkX, chunkZ);
		}

		for (unsigned int i = 0; i < 4; i++) {
			Vec3 neighborOffset = Block::cubeFaces[i].normal;
			ChunkCoord neighborChunkCoord = { chunkCoord.x + (int)neighborOffset.x, chunkCoord.z + (int)neighborOffset.z };

			Chunk* neighbor = chunkList->GetChunk(neighborChunkCoord);
			if (neighbor == nullptr) continue;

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

					ChunkCoord playerChunkPos = chunkList->GetChunkCoord(player->GetWorldPosition());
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
		ChunkCoord chunkPos = chunkList->GetChunkCoord(player->GetWorldPosition());

		while (!threadKill) {
			if (hasGenerated && chunkPos == chunkList->GetChunkCoord(player->GetWorldPosition())) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				continue;
			}

			hasGenerated = true;
			chunkPos = chunkList->GetChunkCoord(player->GetWorldPosition());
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
		auto it = chunkList->chunks.find(chunkCoord);
		if (it == chunkList->chunks.end()) return false;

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
		ChunkCoord playerChunkPos = chunkList->GetChunkCoord(player->GetWorldPosition());

		while (!threadKill) {
			ChunkCoord currentPlayerChunk = chunkList->GetChunkCoord(player->GetWorldPosition());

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
					}
					else it++;
				}

				// Store chunks in cache to disk if too far
				for (auto it = cachedChunks.begin(); it != cachedChunks.end();) {
					if (!playerChunkPos.IsWithinDistance(*it, chunkDiskDistance)) {
						if (chunkList->dirtyChunks.find(*it) == chunkList->dirtyChunks.end()) {
							it++;
							continue;
						}

						if (!SaveChunkToDisk(*it)) {
							it++;
							continue;
						}

						Chunk* chunk = &chunkList->chunks.at(*it);

						meshManager->ReleaseDeferred(chunk->GetName());

						chunk->UnlinkNeighbors();
						chunkList->chunks.erase(*it);
						chunkList->dirtyChunks.erase(*it);
						it = cachedChunks.erase(it);
					}
					else it++;
				}
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
	}

	void Init(Core* core, Renderer* renderer, MeshManager* meshManager, ChunkList* chunkList_, Player* player) {
		chunkList = chunkList_;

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

		for (const ChunkCoord& chunkCoord : activeChunks) {
			chunkGameObjects.push_back(chunkList->chunks.at(chunkCoord).GetGameObject());
		}

		renderer->DrawStatic(core, meshManager, chunkGameObjects, viewProjection);
	}
};