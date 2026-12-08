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
		shaders.Load(core, "Static", "Shader/Static.hlsl", "Shader/Static.hlsl");
		psos.CreatePSO(core, "Static", shaders.GetVS("Static"), shaders.GetPS("Static"), Mesh::GetInputLayoutStatic());

		shaders.Load(core, "Animated", "Shader/Animated.hlsl", "Shader/Animated.hlsl");
		psos.CreatePSO(core, "Animated", shaders.GetVS("Animated"), shaders.GetPS("Animated"), Mesh::GetInputLayoutAnimated());
	}

	void Update(const std::string& var, const void* data) {
		shaders.Update("Static", var, data);
		shaders.Update("Animated", var, data);
	}

	void LoadTextures(Core* core, const std::vector<std::string>& textureFilenames) {
		textures.LoadTextures(core, textureFilenames);
	}

	void UpdateWVP(const Matrix& world, const Matrix& viewProjection) {
		Update("World", &world);
		Update("ViewProjection", &viewProjection);
	}

	void UpdateLighting() {
		Update("lightDirection", &lightDirection);
		Update("ambientLight", &ambientLight);
		Update("lightColour", &lightColour);
	}

	void UpdateAnimation(AnimatedGameObject& gameObject, const float& deltaTime) {
		gameObject.animationInstance.Update(gameObject.currentAnimation, deltaTime);
		Update("Bones", gameObject.animationInstance.matrices);
	}

	void DrawStatic(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Static");

		for (unsigned int i = 0; i < objects.size(); i++) {
			UpdateWVP(objects[i].World(), viewProjection);
			UpdateLighting();

			shaders.Apply(core, "Static");

			for (const std::string& textureFilename : objects[i].textureFilenames) {
				shaders.UpdateTexturePS(core, textures.Find(textureFilename));
			}

			Mesh* mesh = meshManager->Get(objects[i].meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}

	void DrawAnimated(Core* core, MeshManager* meshManager, const std::span<AnimatedGameObject> objects, const Matrix& viewProjection, const float& deltaTime) {
		core->BeginRenderPass();
		psos.Bind(core, "Animated");

		for (unsigned int i = 0; i < objects.size(); i++) {
			UpdateWVP(objects[i].World(), viewProjection);
			UpdateLighting();
			UpdateAnimation(objects[i], deltaTime);

			shaders.Apply(core, "Animated");

			for (const std::string& textureFilename : objects[i].textureFilenames) {
				shaders.UpdateTexturePS(core, textures.Find(textureFilename));
			}

			Mesh* mesh = meshManager->Get(objects[i].meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}

	void Release() {
		textures.Release();
		shaders.Release();
		psos.Release();
	}
};