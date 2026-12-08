#pragma once

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "Core.hpp"

#include <unordered_map>
#include <d3d12.h>
#include <string>

class TextureArray {
private:
	ID3D12Resource* textureArray;
	unsigned int textureCount;

	void CreateTexture(Core* core, int width, int height, unsigned char** images) {
		D3D12_HEAP_PROPERTIES heapDesc;
		memset(&heapDesc, 0, sizeof(D3D12_HEAP_PROPERTIES));
		heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC textureDesc;
		memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
		textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.DepthOrArraySize = textureCount;
		textureDesc.MipLevels = 1;
		textureDesc.Format = format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
		core->GetDevice()->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&textureArray));

		core->UploadTextureArray(textureArray, textureDesc, images, textureCount);

		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->GetDescriptorHeap().GetNextCPUHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

		srvDesc.Format = format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
		srvDesc.Texture2DArray.MostDetailedMip = 0;
		srvDesc.Texture2DArray.MipLevels = 1;
		srvDesc.Texture2DArray.FirstArraySlice = 0;
		srvDesc.Texture2DArray.ArraySize = textureCount;
		srvDesc.Texture2DArray.PlaneSlice = 0;
		srvDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;

		core->GetDevice()->CreateShaderResourceView(textureArray, &srvDesc, srvHandle);
		heapOffset = core->GetDescriptorHeap().GetUsedHeap() - 1;
	}

public:
	int heapOffset;
	static constexpr DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

	void Init(Core* core, const std::vector<std::string>& filenames) {
		if (filenames.empty()) return;

		textureCount = unsigned int(filenames.size());

		int width = 0;
		int height = 0;
		unsigned char** images = new unsigned char*[textureCount];

		for (unsigned int i = 0; i < textureCount; i++) {
			int channels = 0;
			int w, h;

			unsigned char* texels = stbi_load(filenames[i].c_str(), &w, &h, &channels, 0);
			if (width == 0 && height == 0) {
				width = w;
				height = h;
			} else if (width != w || height != h) {
				printf("Texture Import Error: Width and Height aren't the same. Skipping texture...");
				stbi_image_free(texels);
				continue;
			}

			if (channels == 3) {
				channels = 4;
				unsigned char* texelsWithAlpha = new unsigned char[width * height * channels];
				for (int i = 0; i < (width * height); i++) {
					texelsWithAlpha[i * 4] = texels[i * 3];
					texelsWithAlpha[(i * 4) + 1] = texels[(i * 3) + 1];
					texelsWithAlpha[(i * 4) + 2] = texels[(i * 3) + 2];
					texelsWithAlpha[(i * 4) + 3] = 255;
				}

				images[i] = texelsWithAlpha;
				stbi_image_free(texels);
			}
			else {
				images[i] = texels;
			}
		}

		CreateTexture(core, width, height, images);
	}

	void Release() {
		if (textureArray != nullptr)
			textureArray->Release();
	}
};

class TextureManager {
private:
	std::unordered_map<std::string, unsigned int> textures;
	std::vector<TextureArray> textureArrays;

public:
	void LoadTextures(Core* core, const std::vector<std::string>& filenames) {
		TextureArray textureArray;
		textureArray.Init(core, filenames);
		textureArrays.push_back(textureArray);

		unsigned int index = unsigned int(textureArrays.size()) - 1;

		for (std::string filename : filenames) {
			auto it = textures.find(filename);
			if (it != textures.end()) continue;

			textures.insert({ filename, index });
		}
	}

	int Find(const std::string& filename) const {
		auto it = textures.find(filename);
		if (it == textures.end()) return 0;
		
		TextureArray textureArray = textureArrays[it->second];
		return textureArray.heapOffset;
	}

	void Release() {
		for (TextureArray& textureArray : textureArrays) textureArray.Release();
		textures.clear();
	}
};