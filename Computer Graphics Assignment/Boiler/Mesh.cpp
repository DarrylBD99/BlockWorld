#include "Mesh.hpp"

void Mesh::CreateGPUBuffer(ID3D12Resource*& buffer, Core* core, const void* data, UINT sizeInBytes, D3D12_RESOURCE_STATES finalState) {
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;

	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = sizeInBytes;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	core->GetDevice()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));
	core->UploadResource(buffer, data, sizeInBytes, finalState);
}

void Mesh::CreateCubeFace(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, Vec3 normal, Vec3 up, const Vec3& offset) {
	Vec3 right = normal.Cross(up);
	Vec3 corner = Vec3(0.5f) + (normal - right - up) * 0.5f; // made position from a corner, saving headache on collision box
	corner += offset;

	unsigned int baseIndex = (unsigned int)vertices.size();

	vertices.push_back({ corner				, normal, 0, 1});
	vertices.push_back({ corner + up		, normal, 0, 0});
	vertices.push_back({ corner + right + up, normal, 1, 0});
	vertices.push_back({ corner + right		, normal, 1, 1});

	indices.push_back(baseIndex);
	indices.push_back(baseIndex + 1);
	indices.push_back(baseIndex + 2);

	indices.push_back(baseIndex);
	indices.push_back(baseIndex + 2);
	indices.push_back(baseIndex + 3);
}

D3D12_INPUT_LAYOUT_DESC Mesh::GetInputLayout() {
	static const D3D12_INPUT_ELEMENT_DESC inputLayout[3] = {
		{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0},
		{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 }
	};

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

	inputLayoutDesc.NumElements = 3;
	inputLayoutDesc.pInputElementDescs = inputLayout;

	return inputLayoutDesc;
}

void Mesh::CreateCube(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, const Vec3& offset) {
	CreateCubeFace(vertices, indices, Vec3(0, 0, 1), Vec3(0, 1, 0), offset); // North
	CreateCubeFace(vertices, indices, Vec3(0, 0, -1), Vec3(0, 1, 0), offset); // South
	CreateCubeFace(vertices, indices, Vec3(1, 0, 0), Vec3(0, 1, 0), offset); // West
	CreateCubeFace(vertices, indices, Vec3(-1, 0, 0), Vec3(0, 1, 0), offset); // East
	CreateCubeFace(vertices, indices, Vec3(0, 1, 0), Vec3(0, 0, 1), offset); // Top
	CreateCubeFace(vertices, indices, Vec3(0, -1, 0), Vec3(0, 0, 1), offset); // Bottom
}

void Mesh::Init(Core* core, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
	unsigned int vbSize = vertices.size() * sizeof(Vertex);
	unsigned int ibSize = indices.size() * sizeof(unsigned int);
	indexCount = indices.size();

	CreateGPUBuffer(vertexBuffer, core, vertices.data(), vbSize, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.StrideInBytes = sizeof(Vertex);
	vbView.SizeInBytes = vbSize;

	CreateGPUBuffer(indexBuffer, core, indices.data(), ibSize, D3D12_RESOURCE_STATE_INDEX_BUFFER);
	ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
	ibView.Format = DXGI_FORMAT_R32_UINT;
	ibView.SizeInBytes = ibSize;
}

void Mesh::Draw(Core* core) const {
	core->GetCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	core->GetCommandList()->IASetVertexBuffers(0, 1, &vbView);
	core->GetCommandList()->IASetIndexBuffer(&ibView);
	core->GetCommandList()->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

Mesh* MeshManager::CreateCube(Core* core) {
	std::vector<Vertex> verts; std::vector<unsigned int> idx;
	Mesh::CreateCube(verts, idx);
	return Add(core, "Cube", verts, idx);
}

Mesh* MeshManager::Add(Core* core, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
	Mesh& m = meshes[name];
	m.Init(core, vertices, indices);

	return &m;
}