#pragma once

#include "Core.hpp"
#include "ConstantBuffer.hpp"

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>

struct Shader {
	ID3DBlob* vs = nullptr;
	ID3DBlob* ps = nullptr;

	ConstantBuffer vsConstantBuffer;
	ConstantBuffer psConstantBuffer;
};

class ShaderManager{
private:
	std::unordered_map<std::string, Shader> shaders;
	std::unordered_map<std::string, int> textureBindPoints;
	
	ID3DBlob* CompileFile(Core* core, const std::string& filename, const std::string& entryPoint, const std::string& target, ConstantBuffer& constantBuffer, const unsigned int maxDrawCalls = 4096) {
		std::ifstream file(filename);
		if (!file.is_open()) {
			MessageBoxA(nullptr, ("Could not open shader file:\n" + filename).c_str(), "Shader Load Failure", 0);
			exit(0);
		}

		std::stringstream buffer;
		buffer << file.rdbuf();
		std::string source = buffer.str();

		ID3DBlob* shader = nullptr;
		ID3DBlob* status = nullptr;
		HRESULT hr = D3DCompile(source.c_str(), source.size(), filename.c_str(), nullptr, nullptr, entryPoint.c_str(), target.c_str(), 0, 0, &shader, &status);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (char*)status->GetBufferPointer(), ("Shader Compilation Failure: " + filename).c_str(), 0);
			exit(0);
		}

		ID3D12ShaderReflection* reflection = nullptr;
		D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
		D3D12_SHADER_DESC desc;
		reflection->GetDesc(&desc);

		unsigned int constantBufferCount = 256;
		for (unsigned int i = 0; i < desc.ConstantBuffers; i++) {
			D3D12_SHADER_BUFFER_DESC cbDesc;
			reflection->GetConstantBufferByIndex(i)->GetDesc(&cbDesc);
			constantBufferCount = std::max(constantBufferCount, cbDesc.Size);
		}

		for (unsigned int i = 0; i < desc.BoundResources; i++) {
			D3D12_SHADER_INPUT_BIND_DESC bindDesc;
			reflection->GetResourceBindingDesc(i, &bindDesc);
			if (bindDesc.Type == D3D_SIT_TEXTURE)
				textureBindPoints[bindDesc.Name] = bindDesc.BindPoint;
		}
		reflection->Release();
		
		constantBuffer.Init(core, shader, constantBufferCount, maxDrawCalls);

		return shader;
	}

public:
	Shader* Load(Core* core, const std::string& name, const std::string& vsFile, const std::string& psFile, const unsigned int maxDrawCalls = 4096) {
		auto [it, inserted] = shaders.try_emplace(name);
		if (!inserted) return &it->second;

		Shader& shader = it->second;

		shader.vs = CompileFile(core, vsFile, "VS", "vs_5_0", shader.vsConstantBuffer, maxDrawCalls);
		shader.ps = CompileFile(core, psFile, "PS", "ps_5_0", shader.psConstantBuffer, maxDrawCalls);

		return &shader;
	}

	ID3DBlob* GetVS(const std::string& name) { return shaders.at(name).vs; }
	ID3DBlob* GetPS(const std::string& name) { return shaders.at(name).ps; }

	// Write a named variable into whichever constant buffer (vertex / pixel) declares it
	void Update(const std::string& shaderName, const std::string& variable, const void* data) {
		if (shaders.find(shaderName) == shaders.end()) return;
		
		Shader& shader = shaders.at(shaderName);
		shader.vsConstantBuffer.Update(variable, data);
		shader.psConstantBuffer.Update(variable, data);
	}

	void Apply(Core* core, const std::string& shaderName) {
		Shader& shader = shaders.at(shaderName);
		core->GetCommandList()->SetGraphicsRootConstantBufferView(0, shader.vsConstantBuffer.GetGPUAddress());
		shader.vsConstantBuffer.Next();
		
		core->GetCommandList()->SetGraphicsRootConstantBufferView(1, shader.psConstantBuffer.GetGPUAddress());
		shader.psConstantBuffer.Next();
	}

	void BindTexturePS(Core* core, int heapOffset) {
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
		handle.ptr += static_cast<UINT64>(heapOffset) * core->GetDescriptorHeap().GetIncrementSize();
		core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
	}

	void UpdateTexturePS(Core* core, int heapOffset) {
		unsigned int bindPoint = textureBindPoints.at("textures");
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
		handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->GetDescriptorHeap().GetIncrementSize();
		core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
	}

	void UpdateNormalTexturePS(Core* core, int heapOffset) {
		unsigned int bindPoint = textureBindPoints.at("normalTextures");
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
		handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->GetDescriptorHeap().GetIncrementSize();
		core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
	}

	void Release() {
		for (auto& entry : shaders) {
			Shader& shader = entry.second;
			shader.vsConstantBuffer.Release();
			if (shader.vs != nullptr) shader.vs->Release();

			shader.psConstantBuffer.Release();
			if (shader.ps != nullptr) shader.ps->Release();
		}
		
		shaders.clear();
	}
};