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
#include <span>
#include <string>

class Renderer {
private:
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;

	inline static const Vec3 lightDirection = Vec3(0.65f, -0.75f, 0.45f).Normalize();
	static constexpr float ambientLight = 0.35f;
	inline static const Color lightColour = Color(0.70f, 0.68f, 0.62f);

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

	void Draw(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Static");

		for (unsigned int i = 0; i < objects.size(); i++) {
			// Camera View
			Matrix world = objects[i].World();
			Update("World", &world);
			Update("ViewProjection", &viewProjection);

			// Lighting
			Update("lightDirection", &lightDirection);
			Update("ambientLight", &ambientLight);
			Update("lightColour", &lightColour);

			shaders.Apply(core, "Static");

			for (const std::string& textureFilename : objects[i].textureFilenames) {
				shaders.UpdateTexturePS(core, textures.Find(textureFilename));
			}

			Mesh* mesh = meshManager->Get(objects[i].meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}
};