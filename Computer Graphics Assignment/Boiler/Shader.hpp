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
	
	ID3DBlob* CompileFile(Core* core, const std::string& filename, const std::string& entryPoint, const std::string& target, ConstantBuffer& constantBuffer, const unsigned int maxDrawCalls = 4096);

public:
	ID3DBlob* GetVS(const std::string& name) { return shaders.at(name).vs; }
	ID3DBlob* GetPS(const std::string& name) { return shaders.at(name).ps; }
	
	Shader* Load(Core* core, const std::string& name, const std::string& vsFile, const std::string& psFile, const unsigned int maxDrawCalls = 4096);
	void Update(const std::string& shaderName, const std::string& variable, const void* data);
	void Apply(Core* core, const std::string& shaderName);

	void BindTexturePS(Core* core, int heapOffset);
	void UpdateTexturePS(Core* core, int heapOffset);
	void UpdateNormalTexturePS(Core* core, int heapOffset);

	void Release();
};