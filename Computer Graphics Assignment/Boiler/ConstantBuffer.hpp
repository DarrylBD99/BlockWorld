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

	ID3D12Resource* constantBuffer;
	unsigned char* buffer;
	unsigned int cbSizeInBytes;
	unsigned int maxDrawCalls;
	unsigned int offsetIndex;
public:
	void Init(Core* core, ID3DBlob* shader, unsigned int sizeInBytes, unsigned int maxDrawCalls_ = 1024);
	void Update(const std::string& name, const void* data);
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUAddress() const;

	void Next();
};