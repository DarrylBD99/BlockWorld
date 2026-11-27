#pragma once

#include "Core.hpp"
#include "ConstantBuffer.hpp"
#include "Math.h"
#include "Pipeline.hpp"

#include <string>

struct PRIM_VERTEX {
	Vec3 position;
	Color colour;
};

class Primative {
private:

public:
	ID3D12Resource* vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;

	D3D12_INPUT_ELEMENT_DESC inputLayout[2];
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

	void Init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices);
	void Draw(Core* core);
};

class PrimativeRender {
private:
	PSOManager psos;
	Primative prim;

	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	ConstantBuffer constantBuffer;

public:
	void CompileShaders();
	void Init(Core* core);

	void Update(const std::string& var, const void* data);
	void Draw(Core* core);
};