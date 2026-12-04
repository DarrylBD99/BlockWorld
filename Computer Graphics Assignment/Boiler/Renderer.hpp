#pragma once

#include "Math.h"
#include "Mesh.hpp"
#include "ConstantBuffer.hpp"
#include "Pipeline.hpp"
#include "Shader.hpp"
#include "Texture.hpp"
#include "Core.hpp"

#include <d3d12.h>
#include <unordered_map>
#include <vector>
#include <string>

class Renderer {
private:
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;

public:
	TextureManager& GetTextures() { return textures; }
	ShaderManager& GetShaders() { return shaders; }

	void Init(Core* core) {
		shaders.Load(core, "Static", "Shader/Vertex.hlsl", "Shader/Pixel.hlsl");
		psos.CreatePSO(core, "Static", shaders.GetVS("Static"), shaders.GetPS("Static"), Mesh::GetInputLayout());
	}

	void Update(const std::string& var, const void* data) {
		shaders.Update("Static", var, data);
	}

	void LoadTextures(Core* core, const std::vector<std::string>& textureFilenames) {
		textures.LoadTextures(core, textureFilenames);
	}

	void Draw(Core* core, const std::vector<GameObject>& objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Static");

		for (const GameObject& obj : objects) {
			Matrix world = obj.World();
			shaders.Update("Static", "World", &world);
			shaders.Update("Static", "ViewProjection", &viewProjection);
			shaders.Apply(core, "Static");

			for (std::string textureFilename : obj.textureFilenames) {
				shaders.UpdateTexturePS(core, textures.Find(textureFilename));
			}

			if (obj.mesh == nullptr) continue;
			obj.mesh->Draw(core);
		}
	}
};