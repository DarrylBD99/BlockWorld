#pragma once

#include "Math.h"
#include "Core.hpp"
#include "Animation.hpp"

#include <d3d12.h>
#include <unordered_map>

struct Vertex {
	Vec3 position = {};
	Vec3 normal = {};
	Vec4 tangent = {};
	float u = 0.0f, v = 0.0f;

	unsigned int textureIndex = 0;
};

struct AnimatedVertex {
	Vec3 position = {};
	Vec3 normal = {};
	Vec4 tangent = {};
	float u = 0.0f, v = 0.0f;
	unsigned int bonesIDs[4] = {};
	float boneWeights[4] = {};

	unsigned int textureIndex = 0;
};

struct Instance {
	Matrix w = {};
};

class Mesh {
private:
	ID3D12Resource* vertexBuffer = nullptr;
	ID3D12Resource* indexBuffer = nullptr;
	ID3D12Resource* instanceBuffer = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vbView = {};
	D3D12_INDEX_BUFFER_VIEW  ibView = {};
	D3D12_VERTEX_BUFFER_VIEW instanceView = {};

	unsigned int indexCount = 0;
	unsigned int instanceCount = 1;
	
public:
	static Vertex AddVertex(const Vec3& position, const Vec3& normal, const Vec4& tangent, const float u, const float v, const unsigned int textureIndex = 0);
	static Vertex AddVertex(const Vec3& position, const Vec3& normal, const Vec3& tangent, const float u, const float v, const unsigned int textureIndex = 0);

	static void CreatePlane(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, Vec3 normal, Vec3 up, const Vec3& centerPos, const float sizeX, const float sizeY, const unsigned int textureIndex = 0);
	static void CreateCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const float size, const Vec3& offset = {}, const unsigned int textureIndex = 0);
	//static void CreateSphere(const int rings, const int segments, const float radius, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const Vec3& offset = {});

	void Init(Core* core, const void* vertices, const int vertexSizeInBytes, const unsigned int numVertices, const unsigned int* indices, const unsigned int numIndices);
	void Init(Core* core, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
	void Init(Core* core, std::vector<AnimatedVertex> vertices, std::vector <unsigned int> indices);

	void AddInstances(Core* core, const void* instances, const int instanceSizeInBytes, const unsigned int numInstances);
	void AddInstances(Core* core, const std::vector<Instance>& instances);

	void Draw(Core* core) const;

	void Release();
};

#include <queue>
#include <deque>
#include <mutex>

class MeshManager {
private:
	struct MeshData {
		std::string name;
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;
	};

	std::unordered_map<std::string, Mesh> meshes;

	std::deque<std::string> deferredMeshNames;
	std::queue<MeshData> deferredMeshes;

	std::queue<std::string> deferredReleasedMesh;

	std::mutex meshMutex;

public:
	//Mesh* CreateCube(Core* core);
	Mesh* Add(Core* core, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
	Mesh* Add(Core* core, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, const std::vector<Instance>& instances);
	Mesh* Add(Core* core, const std::string& name, const std::vector<AnimatedVertex>& vertices, const std::vector<unsigned int>& indices);
	
	void AddDeferred(const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

	Mesh* Get(const std::string& name) {
		auto it = meshes.find(name);
		if (it == meshes.end()) return nullptr;

		return &it->second;
	}

	bool HasDeferred(const std::string& name) const {
		return std::find(deferredMeshNames.begin(), deferredMeshNames.end(), name) != deferredMeshNames.end();
	}

	void CreateDeferred(Core* core);

	bool Release(const std::string& name);
	bool ReleaseDeferred(const std::string& name);

	void ReleaseAll();
	void ReleaseAllDeferred(Core* core);
};

struct GameObject {
	const std::string meshName;
	Vec3 position;
	float scale = 1.0f;
	float yaw = 0.0f;

	std::vector<std::string> textureFilenames;
	std::vector<std::string> normalTexturesFilenames;
	Color overlay { 1.0f };
	
	Matrix World() const {
		return Matrix::Translate(position.x, position.y, position.z) * Matrix::Scale(scale);
	}
};

struct AnimatedGameObject {
	const std::string meshName;
	Vec3 position;
	float scale = 1.0f;
	float yaw = 0.0f;

	std::vector<std::string> textureFilenames;
	std::vector<std::string> normalTextureFilenames;
	Color overlay{ 1.0f };

	AnimationInstance animationInstance;
	std::string currentAnimation;

	bool visible = true;

	Matrix World() const {
		return Matrix::Translate(position.x, position.y, position.z) * Matrix::RotateY(yaw) * Matrix::Scale(scale);
	}
};