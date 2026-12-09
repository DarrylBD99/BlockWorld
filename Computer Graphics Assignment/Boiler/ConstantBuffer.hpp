#pragma once
#include <string>
#include <map>
#include "Core.hpp"

struct ConstantBufferVariable
{
	unsigned int offset;
	unsigned int size;
};

class ConstantBuffer {
private:
	std::string name;
	std::map<std::string, ConstantBufferVariable> constantBufferData;;

	ID3D12Resource* constantBuffer = nullptr;
	unsigned char* buffer = nullptr;
	unsigned int cbSizeInBytes = 0;
	unsigned int maxDrawCalls = 1024;
	unsigned int offsetIndex = 0;
public:
	void Init(Core* core, ID3DBlob* shader, unsigned int sizeInBytes, unsigned int maxDrawCalls_ = 1024);
	void Update(const std::string& name, const void* data);
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUAddress() const;
	void Release();

	void Next();
	bool Has(const std::string& name) const { return constantBufferData.find(name) != constantBufferData.end(); }
};