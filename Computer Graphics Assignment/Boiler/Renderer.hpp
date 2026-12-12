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
#include <random>

class Renderer {
private:
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;

	inline static const Vec3 lightDirection = Vec3(0.65f, 0.75f, -0.45f).Normalize();
	static constexpr float ambientLight = 0.45f;
	inline static const Color lightColour = Color(1.0f, 1.0f, 1.0f);
	static constexpr unsigned int cloudCount = 20;

	GameObject skyBoxGameObject = {
		"SKYBOX",
		{0.0f},
		1000.0f,
		0.0f,
		{
			"Models/Textures/SkyBox_North.png",   // north
			"Models/Textures/SkyBox_South.png",   // south
			"Models/Textures/SkyBox_East.png",    // east
			"Models/Textures/SkyBox_West.png",    // west
			"Models/Textures/SkyBox_Top.png",     // top
			"Models/Textures/SkyBox_Bottom.png"   // bottom
		}
	};

	GameObject cloudGameObject = {
		"CLOUD"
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

	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutInstanced() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayout[9] = {
			{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0},
			{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
			{ "WORLD" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
			{ "WORLD" , 1, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
			{ "WORLD" , 2, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 32, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
			{ "WORLD" , 3, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 48, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
			{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(Vertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}
		};

		return { inputLayout, 9 };
	}

public:
	TextureManager& GetTextures() { return textures; }
	ShaderManager& GetShaders() { return shaders; }

	void Init(Core* core) {
		shaders.Load(core, "Instanced", "Shader/Instanced.hlsl", "Shader/Pixel.hlsl", 4);
		psos.CreatePSO(core, "Instanced", shaders.GetVS("Instanced"), shaders.GetPS("Instanced"), GetInputLayoutInstanced());

		shaders.Load(core, "Static", "Shader/Static.hlsl", "Shader/Pixel.hlsl");
		psos.CreatePSO(core, "Static", shaders.GetVS("Static"), shaders.GetPS("Static"), GetInputLayoutStatic());

		shaders.Load(core, "Animated", "Shader/Animated.hlsl", "Shader/Pixel.hlsl");
		psos.CreatePSO(core, "Animated", shaders.GetVS("Animated"), shaders.GetPS("Animated"), GetInputLayoutAnimated());

		shaders.Load(core, "Skybox", "Shader/Static.hlsl", "Shader/PixelUnshaded.hlsl");
		psos.CreatePSO(core, "Skybox", shaders.GetVS("Skybox"), shaders.GetPS("Skybox"), GetInputLayoutStatic());
	}

	void Update(const std::string& var, const void* data) {
		shaders.Update("Static", var, data);
		shaders.Update("Animated", var, data);
		shaders.Update("Skybox", var, data);
		shaders.Update("Instanced", var, data);
	}

	void LoadTextures(Core* core, const std::vector<std::string>& textureFilenames) {
		textures.LoadTextures(core, textureFilenames);
	}

	void UpdateWVP(const Matrix& world, const Matrix& viewProjection) {
		Update("World", &world);
		Update("ViewProjection", &viewProjection);
	}

	void UpdateTextures(Core* core, const Color& overlay, const std::vector<std::string>& textureFilenames, const std::vector<std::string>& normalTextureFilenames) {
		Update("colorOverlay", &overlay);
		
		int textureFlag = textureFilenames.empty() ? 0 : 1;
		int normalFlag = normalTextureFilenames.empty() ? 0 : 1;

		Update("hasTexture", &textureFlag);
		for (const std::string& textureFilename : textureFilenames) {
			shaders.UpdateTexturePS(core, textures.Find(textureFilename));
		}

		Update("hasNormalMap", &normalFlag);
		for (const std::string& normalTextureFilename : normalTextureFilenames) {
			shaders.UpdateNormalTexturePS(core, textures.Find(normalTextureFilename));
		}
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
		// Create Basic Sky Box
		std::vector<Vertex> skyBoxVertices;
		std::vector<unsigned int> skyBoxIndices;

		for (unsigned int i = 0; i < 6; i++) {
			Mesh::CreatePlane(skyBoxVertices, skyBoxIndices, skyboxNormals[i ^ 1], skyboxUp[i], skyboxNormals[i] * 0.5, 1.0f, 1.0f, i);
		}

		LoadTextures(core, skyBoxGameObject.textureFilenames);
		meshManager->Add(core, skyBoxGameObject.meshName, skyBoxVertices, skyBoxIndices);

		// Create Clouds with mesh instancing
		std::vector<Vertex> cloudVertices;
		std::vector<unsigned int> cloudIndices;
		
		Mesh::CreateCube(cloudVertices, cloudIndices, 1.0f);
		
		std::mt19937 rng(std::random_device{}());
		std::vector<Instance> cloudInstances;

		// Cloud distribution
		std::uniform_real_distribution<float> cloudPosition(-200.0f, 200.0f);
		std::uniform_real_distribution<float> cloudHeight(300.0f, 350.0f);
		std::uniform_real_distribution<float> cloudScale(20.0f, 40.0f);
		std::uniform_real_distribution<float> cloudScaleVertical(5.0f, 8.0f);

		for (unsigned int i = 0; i < cloudCount; i++) {
			Matrix translate = Matrix::Translate(cloudPosition(rng), cloudHeight(rng), cloudPosition(rng));
			Matrix scale = Matrix::Scale(cloudScale(rng), cloudScaleVertical(rng), cloudScale(rng));

			cloudInstances.push_back({ translate * scale });
		}

		meshManager->Add(core, cloudGameObject.meshName, cloudVertices, cloudIndices, cloudInstances);
	}

	void DrawInstanced(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Instanced");

		for (unsigned int i = 0; i < objects.size(); i++) {
			GameObject& object = objects[i];

			UpdateWVP(object.World(), viewProjection);
			UpdateLighting();
			UpdateTextures(core, object.overlay, object.textureFilenames, object.normalTexturesFilenames);
			shaders.Apply(core, "Instanced");

			Mesh* mesh = meshManager->Get(object.meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}

	void DrawSkyBox(Core* core, MeshManager* meshManager, const Matrix& viewProjection, const Vec3& cameraPos) {
		cloudGameObject.position.x = cameraPos.x;
		cloudGameObject.position.z = cameraPos.z;
		std::span<GameObject> cloudSpan = { &cloudGameObject, 1 };

		DrawInstanced(core, meshManager, cloudSpan, viewProjection);
		
		core->BeginRenderPass();
		psos.Bind(core, "Skybox");

		UpdateWVP(Matrix::Translate(cameraPos) * Matrix::Scale(skyBoxGameObject.scale), viewProjection);
		UpdateTextures(core, skyBoxGameObject.overlay, skyBoxGameObject.textureFilenames, skyBoxGameObject.normalTexturesFilenames);
		shaders.Apply(core, "Skybox");
		
		Mesh* mesh = meshManager->Get(skyBoxGameObject.meshName);

		if (mesh == nullptr) return;
		mesh->Draw(core);
	}

	void DrawStatic(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
		core->BeginRenderPass();
		psos.Bind(core, "Static");

		for (unsigned int i = 0; i < objects.size(); i++) {
			GameObject& object = objects[i];
			
			UpdateWVP(object.World(), viewProjection);
			UpdateLighting();
			UpdateTextures(core, object.overlay, object.textureFilenames, object.normalTexturesFilenames);
			shaders.Apply(core, "Static");
			
			Mesh* mesh = meshManager->Get(object.meshName);

			if (mesh == nullptr) continue;
			mesh->Draw(core);
		}
	}

	void DrawAnimated(Core* core, MeshManager* meshManager, const std::span<AnimatedGameObject> objects, const Matrix& viewProjection, const float& deltaTime) {
		core->BeginRenderPass();
		psos.Bind(core, "Animated");

		for (unsigned int i = 0; i < objects.size(); i++) {
			AnimatedGameObject& object = objects[i];
			if (!object.visible) continue;

			UpdateWVP(object.World(), viewProjection);
			UpdateLighting();
			UpdateTextures(core, object.overlay, object.textureFilenames, object.normalTextureFilenames);
			UpdateAnimation(object, deltaTime);
			shaders.Apply(core, "Animated");
			
			Mesh* mesh = meshManager->Get(object.meshName);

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