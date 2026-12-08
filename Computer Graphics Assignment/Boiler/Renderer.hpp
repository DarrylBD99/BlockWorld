#pragma once

#include "Math.h"
#include "Mesh.hpp"
#include "ConstantBuffer.hpp"
#include "Pipeline.hpp"
#include "Shader.hpp"
#include "Texture.hpp"
#include "Core.hpp"
#include "UserInterface.hpp"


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

	GameObject skyBoxGameObject = {
		"SKYBOX",
		{},
		1000.0f,
		{
			"Models/Textures/SkyBox_North.png",   // north
			"Models/Textures/SkyBox_South.png",   // south
			"Models/Textures/SkyBox_East.png",    // east
			"Models/Textures/SkyBox_West.png",    // west
			"Models/Textures/SkyBox_Top.png",     // top
			"Models/Textures/SkyBox_Bottom.png"   // bottom
		}
	};

	static inline const Vec3 skyboxNormals[6] = {
		{ 0, 0, 1}, // north
		{ 0, 0,-1}, // south
		{ 1, 0, 0}, // east
		{-1, 0, 0}, // west
		{ 0, 1, 0}, // top
		{ 0,-1, 0}, // bottom
	};

	static inline const Vec3 skyboxUp[6] = {
		{0, 1, 0}, // north
		{0, 1, 0}, // south
		{0, 1, 0}, // east
		{0, 1, 0}, // west
		{0, 0, 1}, // top
		{0, 0, 1}, // bottom
	};

	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutStatic() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayout[5] = {
			{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0},
			{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(Vertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}
		};

		return { inputLayout, 5 };
	}

	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutAnimated() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayout[7] = {
			{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0},
			{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "BONEIDS" , 0, DXGI_FORMAT_R32G32B32A32_UINT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "BONEWEIGHTS" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(AnimatedVertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}
		};

		return { inputLayout, 7 };
	}

public:
	TextureManager& GetTextures() { return textures; }
	ShaderManager& GetShaders() { return shaders; }

	void Init(Core* core) {
		shaders.Load(core, "Static", "Shader/Static.hlsl", "Shader/Static.hlsl");
		psos.CreatePSO(core, "Static", shaders.GetVS("Static"), shaders.GetPS("Static"), GetInputLayoutStatic());

		shaders.Load(core, "Skybox", "Shader/Skybox.hlsl", "Shader/Skybox.hlsl");
		psos.CreatePSO(core, "Skybox", shaders.GetVS("Skybox"), shaders.GetPS("Skybox"), GetInputLayoutStatic());

		shaders.Load(core, "Animated", "Shader/Animated.hlsl", "Shader/Animated.hlsl");
		psos.CreatePSO(core, "Animated", shaders.GetVS("Animated"), shaders.GetPS("Animated"), GetInputLayoutAnimated());
	}

	void Update(const std::string& var, const void* data) {
		shaders.Update("Static", var, data);
		shaders.Update("Animated", var, data);
		shaders.Update("Skybox", var, data);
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

	void CreateSkyBox(Core* core, MeshManager* meshManager) {
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (unsigned int i = 0; i < 6; i++) {
			Mesh::CreatePlane(vertices, indices, skyboxNormals[i ^ 1], skyboxUp[i], skyboxNormals[i] * 0.5, 1.0f, 1.0f, i);
		}

		LoadTextures(core, skyBoxGameObject.textureFilenames);
		Mesh* mesh = meshManager->Add(core, "SKYBOX", vertices, indices);
	}

	void DrawSkyBox(Core* core, MeshManager* meshManager, const Matrix& viewProjection, const Vec3& cameraPos) {
		core->BeginRenderPass();
		psos.Bind(core, "Skybox");

		UpdateWVP(Matrix::Translate(cameraPos) * Matrix::Scale(skyBoxGameObject.scale), viewProjection);
		shaders.Apply(core, "Skybox");

		for (const std::string& textureFilename : skyBoxGameObject.textureFilenames) {
			shaders.UpdateTexturePS(core, textures.Find(textureFilename));
		}

		Mesh* mesh = meshManager->Get(skyBoxGameObject.meshName);

		if (mesh == nullptr) return;
		mesh->Draw(core);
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