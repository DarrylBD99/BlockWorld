#pragma once
#include "Core.hpp"

#include <unordered_map>
#include <string>

class PSOManager {
public:
	std::unordered_map <std::string, ID3D12PipelineState*> psos;

	void CreatePSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout, D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK);
	void Bind(Core* core, std::string name);

	void Release();
};