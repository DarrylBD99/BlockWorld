#include "Primative.hpp"

void Primative::Init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices) {
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;

	D3D12_RESOURCE_DESC vbDesc = {};
	vbDesc.Width = numVertices * vertexSizeInBytes;
	vbDesc.Height = 1;
	vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	vbDesc.DepthOrArraySize = 1;
	vbDesc.MipLevels = 1;
	vbDesc.SampleDesc.Count = 1;
	vbDesc.SampleDesc.Quality = 0;
	vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	core->GetDevice()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&vertexBuffer));
	core->UploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.StrideInBytes = vertexSizeInBytes;
	vbView.SizeInBytes = numVertices * vertexSizeInBytes;

	inputLayout[0] = { "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayout[1] = { "COLOUR" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayoutDesc.NumElements = 2;
	inputLayoutDesc.pInputElementDescs = inputLayout;
}

void Primative::Draw(Core* core) {
	core->GetCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	core->GetCommandList()->IASetVertexBuffers(0, 1, &vbView);
	core->GetCommandList()->DrawInstanced(3, 1, 0, 0);
}

#include <fstream>
#include <sstream>

std::string GetShaderStr(std::string filename) {
	std::ifstream file(filename);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}

void PrimativeRender::CompileShaders() {
	// Compile Shader
	std::string vertexShaderStr = GetShaderStr("Shader/Vertex.hlsl");
	std::string pixelShaderStr = GetShaderStr("Shader/Pixel.hlsl");

	HRESULT hr;
	ID3DBlob* status;
	hr = D3DReadFileToBlob(L"Vertex.cso ", &vertexShader);

	if (FAILED(hr)) {
		hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (char*)status->GetBufferPointer(), "Vertex Shader Compilation Failure", 0);
			exit(0);
		}
		D3DWriteBlobToFile(vertexShader, L"Vertex.cso ", false);
	}

	hr = D3DReadFileToBlob(L"Pixel.cso ", &pixelShader);
	if (FAILED(hr)) {
		hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), nullptr, nullptr, nullptr, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (char*)status->GetBufferPointer(), "Pixel Shader Compilation Failure", 0);
			exit(0);
		}
		D3DWriteBlobToFile(pixelShader, L"Pixel.cso ", false);
	}
}

void PrimativeRender::Init(Core* core) {
	PRIM_VERTEX vertices[3];
	vertices[0].position = Vec3(0, 1.0f, 0);
	vertices[0].colour = Color(0, 1.0f, 0);
	vertices[1].position = Vec3(-1.0f, -1.0f, 0);
	vertices[1].colour = Color(1.0f, 0, 0);
	vertices[2].position = Vec3(1.0f, -1.0f, 0);
	vertices[2].colour = Color(0, 0, 1.0f);

	prim.Init(core, &vertices[0], sizeof(PRIM_VERTEX), 3);
	CompileShaders();
	psos.CreatePSO(core, "Triangle", vertexShader, pixelShader, prim.inputLayoutDesc);
	constantBuffer.Init(core, pixelShader, 256, 2);
}

void PrimativeRender::Update(const std::string& var, const void* data) {
	constantBuffer.Update(var, data);
}

void PrimativeRender::Draw(Core* core) {
	core->BeginRenderPass();
	core->GetCommandList()->SetGraphicsRootConstantBufferView(1, constantBuffer.GetGPUAddress());
	psos.Bind(core, "Triangle");
	prim.Draw(core);
	constantBuffer.Next();
}