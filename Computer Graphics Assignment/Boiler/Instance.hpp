#pragma once

#include "Core.hpp"
#include "Math.h"

#include <d3d12.h>
#include <vector>


class InstanceBuffer {
private:
	ID3D12Resource* instanceBuffer = nullptr;
	unsigned int count = 0;

public:
	void Init(Core* core, const void* instances, const unsigned int sizeInBytes, const unsigned int numInstances) {
		count = numInstances;
		if (count <= 0) return;

		core->CreateGPUBuffer()
	}

	void Init(Core* core, const std::vector<Instance>& instances) {
		Init(core, instances.data(), sizeof(Instance), instances.size());
	}

	void Release() {
		if (instanceBuffer != nullptr) {
			instanceBuffer->Release();
			instanceBuffer = nullptr;
		}
	}
};