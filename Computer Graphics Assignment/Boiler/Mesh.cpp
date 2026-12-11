#include "Mesh.hpp"

Vertex Mesh::AddVertex(const Vec3& position, const Vec3& normal, const Vec4& tangent, const float u, const float v, const unsigned int textureIndex) {
	Vertex vertex;
	vertex.position = position;
	vertex.normal = normal;
	vertex.tangent = tangent;
	vertex.u = u;
	vertex.v = v;
	vertex.textureIndex = textureIndex;
	return vertex;
}

Vertex Mesh::AddVertex(const Vec3& position, const Vec3& normal, const Vec3& tangent, const float u, const float v, const unsigned int textureIndex) {
	return AddVertex(position, normal, Vec4(tangent.x, tangent.y, tangent.z, 1.0f), u, v, textureIndex);
}

void Mesh::CreatePlane(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, Vec3 normal, Vec3 up, const Vec3& centerPos, const float sizeX, const float sizeY, const unsigned int textureIndex) {
	Vec3 right = normal.Cross(up);
	Vec3 halfRight = right * (sizeX * 0.5f);
	Vec3 halfUp = up * (sizeY * 0.5f);

	unsigned int baseIndex = (unsigned int)vertices.size();

	vertices.push_back(AddVertex(centerPos - halfRight - halfUp, normal, right, 0, 1, textureIndex));
	vertices.push_back(AddVertex(centerPos - halfRight + halfUp, normal, right, 0, 0, textureIndex));
	vertices.push_back(AddVertex(centerPos + halfRight + halfUp, normal, right, 1, 0, textureIndex));
	vertices.push_back(AddVertex(centerPos + halfRight - halfUp, normal, right, 1, 1, textureIndex));

	indices.push_back(baseIndex);
	indices.push_back(baseIndex + 1);
	indices.push_back(baseIndex + 2);

	indices.push_back(baseIndex);
	indices.push_back(baseIndex + 2);
	indices.push_back(baseIndex + 3);
}

void Mesh::CreateCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const float size, const Vec3& offset, const unsigned int textureIndex) {
	CreatePlane(vertices, indices, Vec3( 0.0f, 0.0f, 1.0f), Vec3(0.0f, 1.0f, 0.0f), offset + Vec3( 0.0f, 0.0f, size * 0.5f), size, size, textureIndex); // North
	CreatePlane(vertices, indices, Vec3( 0.0f, 0.0f,-1.0f), Vec3(0.0f, 1.0f, 0.0f), offset + Vec3( 0.0f, 0.0f,-size * 0.5f), size, size, textureIndex); // South
	CreatePlane(vertices, indices, Vec3( 1.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), offset + Vec3( size * 0.5f, 0.0f, 0.0f), size, size, textureIndex); // West
	CreatePlane(vertices, indices, Vec3(-1.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), offset + Vec3(-size * 0.5f, 0.0f, 0.0f), size, size, textureIndex); // East
	CreatePlane(vertices, indices, Vec3( 0.0f, 1.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f), offset + Vec3( 0.0f, size * 0.5f, 0.0f), size, size, textureIndex); // Top
	CreatePlane(vertices, indices, Vec3( 0.0f,-1.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f), offset + Vec3( 0.0f,-size * 0.5f, 0.0f), size, size, textureIndex); // Bottom
}

//void Mesh::CreateSphere(const int rings, const int segments, const float radius, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const Vec3& offset) {
//	for (int lat = 0; lat <= rings; lat++) {
//		float theta = lat * float(M_PI) / rings;
//		float sinTheta = sinf(theta);
//		float cosTheta = cosf(theta);
//		for (int lon = 0; lon <= segments; lon++) {
//			float phi = lon * 2.0f * float(M_PI) / segments;
//			float sinPhi = sinf(phi);
//			float cosPhi = cosf(phi);
//			Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta, radius * sinTheta * sinPhi);
//			Vec3 normal = position.Normalize();
//			Vec4 tangent = Vec4(sinPhi, 0, -cosPhi, 1);
//			float u = 1.0f - (float)lon / segments;
//			float v = 1.0f - (float)lat / rings;
//			vertices.push_back(AddVertex(position + offset, normal, tangent, u, v));
//
//			if (lat >= rings) continue;
//			if (lon >= segments) continue;
//			int current = lat * (segments + 1) + lon;
//			int next = current + segments + 1;
//			indices.push_back(current);
//			indices.push_back(next);
//			indices.push_back(current + 1);
//			indices.push_back(current + 1);
//			indices.push_back(next);
//			indices.push_back(next + 1);
//		}
//	}
//}

void Mesh::Init(Core* core, const void* vertices, const int vertexSizeInBytes, const unsigned int numVertices, const unsigned int* indices, const unsigned int numIndices) {
	unsigned int vbSize = numVertices * vertexSizeInBytes;
	unsigned int ibSize = numIndices * sizeof(unsigned int);

	indexCount = numIndices;

	core->CreateGPUBuffer(vertexBuffer, vertices, vbSize, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.StrideInBytes = vertexSizeInBytes;
	vbView.SizeInBytes = vbSize;

	core->CreateGPUBuffer(indexBuffer, indices, ibSize, D3D12_RESOURCE_STATE_INDEX_BUFFER);
	ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
	ibView.Format = DXGI_FORMAT_R32_UINT;
	ibView.SizeInBytes = ibSize;
}

void Mesh::Init(Core* core, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
	if (vertices.size() == 0 || indices.size() == 0) return;
	
	Init(core, &vertices[0], sizeof(Vertex), unsigned int(vertices.size()), &indices[0], unsigned int(indices.size()));
}

void Mesh::Init(Core* core, std::vector<AnimatedVertex> vertices, std::vector <unsigned int> indices) {
	if (vertices.size() == 0 || indices.size() == 0) return;

	Init(core, &vertices[0], sizeof(AnimatedVertex), unsigned int(vertices.size()), &indices[0], unsigned int(indices.size()));
}

void Mesh::AddInstances(Core* core, const void* instances, const int instanceSizeInBytes, const unsigned int numInstances) {
	unsigned int instanceSize = numInstances * instanceSizeInBytes;
	instanceCount = numInstances;

	core->CreateGPUBuffer(instanceBuffer, instances, instanceSize, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
	instanceView.BufferLocation = instanceBuffer->GetGPUVirtualAddress();
	instanceView.StrideInBytes = instanceSizeInBytes;
	instanceView.SizeInBytes = numInstances * instanceSizeInBytes;
}

void Mesh::AddInstances(Core* core, const std::vector<Instance>& instances) {
	if (instances.size() == 0) return;

	AddInstances(core, instances.data(), sizeof(Instance), unsigned int(instances.size()));
}

void Mesh::Draw(Core* core) const {
	core->GetCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	if (instanceBuffer != nullptr) {
		D3D12_VERTEX_BUFFER_VIEW views[2] = { vbView, instanceView };
		core->GetCommandList()->IASetVertexBuffers(0, 2, views);
	} else {
		core->GetCommandList()->IASetVertexBuffers(0, 1, &vbView);
	}

	core->GetCommandList()->IASetIndexBuffer(&ibView);
	core->GetCommandList()->DrawIndexedInstanced(indexCount, instanceCount, 0, 0, 0);
}

void Mesh::Release() {
	if (vertexBuffer) {
		vertexBuffer->Release();
		vertexBuffer = nullptr;
		vbView = {};
	}

	if (indexBuffer) {
		indexBuffer->Release();
		indexBuffer = nullptr;
		ibView = {};
		indexCount = 0;
	}

	if (instanceBuffer) {
		instanceBuffer->Release();
		instanceBuffer = nullptr;
		instanceView = {};
		instanceCount = 1;
	}
}

//Mesh* MeshManager::CreateCube(Core* core) {
//	std::vector<Vertex> verts; std::vector<unsigned int> idx;
//	Mesh::CreateCube(verts, idx);
//	return Add(core, "Cube", verts, idx);
//}

Mesh* MeshManager::Add(Core* core, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
	auto it = meshes.find(name);

	if (it != meshes.end()) {
        core->FlushGraphicsQueue();
        it->second.Release();
    }

	Mesh& m = meshes[name];
	m.Init(core, vertices, indices);

	return &m;
}

Mesh* MeshManager::Add(Core* core, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, const std::vector<Instance>& instances) {
	Mesh* m = Add(core, name, vertices, indices);
	m->AddInstances(core, instances);

	return m;
}


Mesh* MeshManager::Add(Core* core, const std::string& name, const std::vector<AnimatedVertex>& vertices, const std::vector<unsigned int>& indices) {
	auto it = meshes.find(name);

	if (it != meshes.end()) {
		core->FlushGraphicsQueue();
		it->second.Release();
	}
	
	Mesh& m = meshes[name];
	m.Init(core, vertices, indices);

	return &m;
}

void MeshManager::AddDeferred(const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
	std::lock_guard<std::mutex> lock(meshMutex);
	deferredMeshes.push({ name, vertices, indices });
	deferredMeshNames.push_back(name);
}

void MeshManager::CreateDeferred(Core* core) {
	bool waited = false;
	for (unsigned int i = 0; i < deferredMeshes.size(); i++) {
		std::lock_guard<std::mutex> lock(meshMutex);
		if (deferredMeshes.empty()) return;
		
		MeshData deferredMesh = std::move(deferredMeshes.front());
		deferredMeshes.pop();
		deferredMeshNames.pop_front();

		if (!waited) { core->WaitForCurrentFrame(); waited = true; }
		Add(core, deferredMesh.name, deferredMesh.vertices, deferredMesh.indices);
	}
}

bool MeshManager::Release(const std::string& name) {
	auto it = meshes.find(name);
	if (it == meshes.end()) return false;

	it->second.Release();
	meshes.erase(it);
	return true;
}

bool MeshManager::ReleaseDeferred(const std::string& name) {
	std::lock_guard<std::mutex> lock(meshMutex);

	deferredReleasedMesh.push(name);
	return true;
}

void MeshManager::ReleaseAll() {
	for (auto& it : meshes) {
		it.second.Release();
	}
	meshes.clear();
}

void MeshManager::ReleaseAllDeferred(Core* core) {
	bool waited = false;

	for (unsigned int i = 0; i < deferredReleasedMesh.size(); i++) {
		std::lock_guard<std::mutex> lock(meshMutex);
		if (deferredReleasedMesh.empty()) return;

		Release(deferredReleasedMesh.front());
		deferredReleasedMesh.pop();

		if (!waited) { core->WaitForCurrentFrame(); waited = true; }
	}
}