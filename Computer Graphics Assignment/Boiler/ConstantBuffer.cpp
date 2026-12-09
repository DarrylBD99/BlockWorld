#include "ConstantBuffer.hpp"

void ConstantBuffer::Init(Core* core, ID3DBlob* shader, unsigned int sizeInBytes, unsigned int maxDrawCalls_) {
	ID3D12ShaderReflection* reflection;
	D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
	D3D12_SHADER_DESC desc;
	reflection->GetDesc(&desc);

	for (unsigned int i = 0; i < desc.ConstantBuffers; i++) {
		ID3D12ShaderReflectionConstantBuffer* cb = reflection->GetConstantBufferByIndex(i);
		D3D12_SHADER_BUFFER_DESC cbDesc;
		cb->GetDesc(&cbDesc);
		unsigned int totalSize = 0;

		for (unsigned int j = 0; j < cbDesc.Variables; j++) {
			ID3D12ShaderReflectionVariable* var = cb->GetVariableByIndex(j);
			D3D12_SHADER_VARIABLE_DESC vDesc;
			var->GetDesc(&vDesc);
			constantBufferData[vDesc.Name] = { vDesc.StartOffset, vDesc.Size };
		}
	}
	reflection->Release();

	cbSizeInBytes = (sizeInBytes + 255) & ~255;
	maxDrawCalls = maxDrawCalls_;
	unsigned int cbSizeInBytesAligned = cbSizeInBytes * maxDrawCalls;
	offsetIndex = 0;

	HRESULT hr;
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;
	D3D12_RESOURCE_DESC cbDesc = {};
	cbDesc.Width = cbSizeInBytesAligned;
	cbDesc.Height = 1;
	cbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	cbDesc.DepthOrArraySize = 1;
	cbDesc.MipLevels = 1;
	cbDesc.SampleDesc.Count = 1;
	cbDesc.SampleDesc.Quality = 0;
	cbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	hr = core->GetDevice()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &cbDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&constantBuffer));
	if (FAILED(hr)) {
		MessageBoxA(nullptr, "Constant buffer creation failed", "Error", 0);
		exit(0);
	}
	
	constantBuffer->Map(0, nullptr, (void**)&buffer);
}

void ConstantBuffer::Update(const std::string& name, const void* data) {
	auto it = constantBufferData.find(name);
	if (it == constantBufferData.end()) return;

	ConstantBufferVariable cbVariable = it->second;
	unsigned int offset = offsetIndex * cbSizeInBytes;
	memcpy(&buffer[offset + cbVariable.offset], data, cbVariable.size);
}

void ConstantBuffer::Release() {
	if (constantBuffer == nullptr) return;
	constantBuffer->Unmap(0, nullptr);
	constantBuffer->Release();
	constantBuffer = nullptr;
	buffer = nullptr;
}

D3D12_GPU_VIRTUAL_ADDRESS ConstantBuffer::GetGPUAddress() const{
	return (constantBuffer->GetGPUVirtualAddress() + (offsetIndex * cbSizeInBytes));
}

void ConstantBuffer::Next() {
	offsetIndex++;
	if (offsetIndex >= maxDrawCalls)
		offsetIndex = 0;
}