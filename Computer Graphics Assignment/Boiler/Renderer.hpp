#pragma once

#include "Math.h"
#include "Mesh.hpp"
#include "ConstantBuffer.hpp"
#include "Pipeline.hpp"
#include "Core.hpp"

#include <d3d12.h>
#include <unordered_map>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

class Renderer {
private:
	inline static std::unordered_map<std::string, ID3DBlob*> shaders;

	PSOManager psos;

	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;

	ConstantBuffer vertexConstantBuffer, pixelConstantBuffer;

	static std::string GetShaderStr(std::string filename) {
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}

public:
	void CompileShaders() {
		HRESULT hr;
		ID3DBlob* status;

		if (shaders.contains("Vertex")) {
			vertexShader = shaders.at("Vertex");
		}
		else {
			std::string vertexShaderStr = GetShaderStr("Shader/Vertex.hlsl");
			hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
			if (FAILED(hr)) {
				MessageBoxA(nullptr, (char*)status->GetBufferPointer(), "Vertex Shader Compilation Failure", 0);
				exit(0);
			}

			shaders["Vertex"] = vertexShader;
		}

		if (shaders.contains("Pixel")) {
			pixelShader = shaders.at("Pixel");
		}
		else {
			std::string pixelShaderStr = GetShaderStr("Shader/Pixel.hlsl");
			hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), nullptr, nullptr, nullptr, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
			if (FAILED(hr)) {
				MessageBoxA(nullptr, (char*)status->GetBufferPointer(), "Pixel Shader Compilation Failure", 0);
				exit(0);
			}

			shaders["Pixel"] = pixelShader;
		}
	}

	void Init(Core* core) {
		CompileShaders();
		psos.CreatePSO(core, "Test", vertexShader, pixelShader, Mesh::GetInputLayout());
		vertexConstantBuffer.Init(core, vertexShader, 256, 4096);
		pixelConstantBuffer.Init(core, pixelShader, 256, 2);
	}

	void Update(const std::string& var, const void* data) {
		vertexConstantBuffer.Update(var, data);
		pixelConstantBuffer.Update(var, data);
	}

	void Draw(Core* core, const std::vector<GameObject>& objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Test");

		for (const GameObject& obj : objects) {
			Matrix world = obj.World();
			vertexConstantBuffer.Update("World", &world);
			vertexConstantBuffer.Update("ViewProjection", &viewProjection);
			core->GetCommandList()->SetGraphicsRootConstantBufferView(0, vertexConstantBuffer.GetGPUAddress());
			obj.mesh->Draw(core);
			vertexConstantBuffer.Next();
		}
	}
};