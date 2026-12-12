#pragma once

#include "Core.hpp"

#include <memory>
#include <unordered_map>
#include <d3d12.h>
#include <string>

class TextureArray {
private:
	ID3D12Resource* textureArray;
	unsigned int textureCount;

	void CreateTexture(Core* core, int width, int height, unsigned char** images);

public:
	int heapOffset;
	static constexpr DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

	void Init(Core* core, const std::vector<std::string>& filenames);
	void Release();
};

class TextureManager {
private:
	std::unordered_map<std::string, unsigned int> textures;
	std::vector<TextureArray> textureArrays;

public:
	void LoadTextures(Core* core, const std::vector<std::string>& filenames);
	int Find(const std::string& filename) const;
	void Release();
};