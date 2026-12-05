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

struct Lighting {
	Vec3 direction = Vec3(0.65f, -0.75f, 0.45f).Normalize();
	float ambient = 0.35f;
	Vec3 color = Vec3(0.70f, 0.68f, 0.62f);
};

class Renderer {
private:
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;

	Lighting lighting;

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

	void Draw(Core* core, MeshManager* meshManager, const std::vector<GameObject>& objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Static");

		for (unsigned int i = 0; i < objects.size(); i++) {
			// Camera View
			Matrix world = objects[i].World();
			Update("World", &world);
			Update("ViewProjection", &viewProjection);

			// Lighting
			Update("lightDirection", &lighting.direction);
			Update("ambient", &lighting.ambient);
			Update("lightColour", &lighting.color);

			shaders.Apply(core, "Static");

			for (std::string textureFilename : objects[i].textureFilenames) {
				shaders.UpdateTexturePS(core, textures.Find(textureFilename));
			}

			Mesh* mesh = meshManager->Get(objects[i].meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}
};