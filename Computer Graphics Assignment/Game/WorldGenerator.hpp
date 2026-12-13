#pragma once

#include "../Boiler/Renderer.hpp"

#include "Chunk.hpp"
#include "Pig.hpp"
#include "Player.hpp"

#include <vector>
#include <deque>
#include <unordered_set>
#include <atomic>
#include <queue>
#include <thread>

#include <random>
#include <cstdint>

#include <fstream>
#include <filesystem>

class WorldGenerator {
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
	std::deque<Vec3> pigQueue;
	std::unordered_set<Chunk*> queuedChunks;
	std::unordered_set<ChunkCoord> activeChunks;

	std::mutex chunkMutex;
	std::condition_variable chunkCV;

	std::mutex pigMutex;
	static constexpr float pigChunkChance = 0.15f;

	ChunkList* chunkList;

public:	
	void AddChunkToQueue(Chunk* chunk);
	void CreateChunkMesh(MeshManager* meshManager);
	void GenerateChunk(int chunkX, int chunkZ);
	void GenerateChunkFromPos(const Player* player, int chunkPosX, int chunkPosZ);
	void GenerateWorld(const Player* player);

	bool LoadChunkFromDisk(ChunkCoord chunkCoord, Chunk* chunk);
	bool SaveChunkToDisk(ChunkCoord chunkCoord);
	void DeleteDiskChunks();
	void UnloadChunk(const ChunkCoord& coord);
	bool LoadChunkFromCache(const ChunkCoord& chunkCoord);
	void UnloadDistanceChunks(const Player* player, MeshManager* meshManager);

	void SpawnPigs(PigSpawner* pigSpawner, PhysicsEngine* physicsEngine);
	void GetPigPositions(const Vec3& chunkPos);

	void Init(Core* core, Renderer* renderer, MeshManager* meshManager, ChunkList* chunkList_, Player* player);
	void WaitForThreads();
	void DrawChunks(Core* core, Renderer* renderer, MeshManager* meshManager, const Matrix& viewProjection);

};