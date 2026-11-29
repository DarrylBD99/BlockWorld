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

	static void TryCompileShaderFile(const std::string shaderName, const std::string filename, ID3DBlob*& shader, const std::string entryPoint, const std::string target) {
		if (shaders.contains(shaderName)) {
			shader = shaders.at(shaderName);
			return;
		}
		
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		std::string shaderString = buffer.str();
		
		ID3DBlob* status;
		HRESULT hr = D3DCompile(shaderString.c_str(), strlen(shaderString.c_str()), nullptr, nullptr, nullptr, entryPoint.c_str(), target.c_str(), 0, 0, &shader, &status);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (char*)status->GetBufferPointer(), "Vertex Shader Compilation Failure", 0);
			exit(0);
		}
		shaders[shaderName] = shader;
	}

public:
	void CompileShaders() {
		TryCompileShaderFile("Vertex", "Shader/Vertex.hlsl", vertexShader, "VS", "vs_5_0");
		TryCompileShaderFile("Pixel", "Shader/Pixel.hlsl", pixelShader, "PS", "ps_5_0");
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