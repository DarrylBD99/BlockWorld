#include "Shader.hpp"

#include <filesystem>

ID3DBlob* ShaderManager::CompileFile(Core* core, const std::string& filename, const std::string& entryPoint, const std::string& target, ConstantBuffer& constantBuffer, const unsigned int maxDrawCalls) {
	std::filesystem::path hlslPath = filename;
	std::filesystem::path csoPath = hlslPath;
	csoPath.replace_extension(".cso");

	ID3DBlob* shader = nullptr;

	// Compiles shader if HLSL is updated or CSO doesn't exist
	bool shouldCompile = !std::filesystem::exists(csoPath) || (std::filesystem::exists(hlslPath) && std::filesystem::last_write_time(hlslPath) > std::filesystem::last_write_time(csoPath));

	if (shouldCompile) {
		ID3DBlob* status = nullptr;
		HRESULT hr = D3DCompileFromFile(hlslPath.c_str(), nullptr, nullptr, entryPoint.c_str(), target.c_str(), 0, 0, &shader, &status);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (char*)status->GetBufferPointer(), ("Shader Compilation Failure: " + filename).c_str(), 0);
			exit(0);
		}

		if (status != nullptr)
			status->Release();

		D3DWriteBlobToFile(shader, csoPath.c_str(), true);
	} else if (FAILED(D3DReadFileToBlob(csoPath.c_str(), &shader))){
		MessageBoxA(nullptr, ("Could not open shader file:\n" + csoPath.string()).c_str(), "Shader Load Failure", 0);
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
		constantBufferCount = max(constantBufferCount, cbDesc.Size);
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

Shader* ShaderManager::Load(Core* core, const std::string& name, const std::string& vsFile, const std::string& psFile, const unsigned int maxDrawCalls) {
	auto [it, inserted] = shaders.try_emplace(name);
	if (!inserted) return &it->second;

	Shader& shader = it->second;

	shader.vs = CompileFile(core, vsFile, "VS", "vs_5_0", shader.vsConstantBuffer, maxDrawCalls);
	shader.ps = CompileFile(core, psFile, "PS", "ps_5_0", shader.psConstantBuffer, maxDrawCalls);

	return &shader;
}

// Write a named variable into whichever constant buffer (vertex / pixel) declares it
void ShaderManager::Update(const std::string& shaderName, const std::string& variable, const void* data) {
	if (shaders.find(shaderName) == shaders.end()) return;

	Shader& shader = shaders.at(shaderName);
	shader.vsConstantBuffer.Update(variable, data);
	shader.psConstantBuffer.Update(variable, data);
}

void ShaderManager::Apply(Core* core, const std::string& shaderName) {
	Shader& shader = shaders.at(shaderName);
	core->GetCommandList()->SetGraphicsRootConstantBufferView(0, shader.vsConstantBuffer.GetGPUAddress());
	shader.vsConstantBuffer.Next();

	core->GetCommandList()->SetGraphicsRootConstantBufferView(1, shader.psConstantBuffer.GetGPUAddress());
	shader.psConstantBuffer.Next();
}

void ShaderManager::BindTexturePS(Core* core, int heapOffset) {
	D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
	handle.ptr += static_cast<UINT64>(heapOffset) * core->GetDescriptorHeap().GetIncrementSize();
	core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
}

void ShaderManager::UpdateTexturePS(Core* core, int heapOffset) {
	unsigned int bindPoint = textureBindPoints.at("textures");
	D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
	handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->GetDescriptorHeap().GetIncrementSize();
	core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
}

void ShaderManager::UpdateNormalTexturePS(Core* core, int heapOffset) {
	unsigned int bindPoint = textureBindPoints.at("normalTextures");
	D3D12_GPU_DESCRIPTOR_HANDLE handle = core->GetDescriptorHeap().GetGPUHandle();
	handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->GetDescriptorHeap().GetIncrementSize();
	core->GetCommandList()->SetGraphicsRootDescriptorTable(2, handle);
}

void ShaderManager::Release() {
	for (auto& entry : shaders) {
		Shader& shader = entry.second;
		shader.vsConstantBuffer.Release();
		if (shader.vs != nullptr) shader.vs->Release();

		shader.psConstantBuffer.Release();
		if (shader.ps != nullptr) shader.ps->Release();
	}

	shaders.clear();
}