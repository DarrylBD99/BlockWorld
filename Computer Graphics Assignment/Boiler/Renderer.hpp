#pragma once

#include "Math.h"
#include "Mesh.hpp"
#include "ConstantBuffer.hpp"
#include "Pipeline.hpp"
#include "Shader.hpp"
#include "Texture.hpp"
#include "Core.hpp"

#include "../Game/Chunk.hpp"

#include <d3d12.h>
#include <unordered_map>
#include <vector>
#include <span>
#include <string>
#include <random>
#include <queue>

class Renderer {
private:
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;

	inline static const Vec3 lightDirection = Vec3(0.65f, 0.75f, -0.45f).Normalize();
	static constexpr float ambientLight = 0.45f;
	inline static const Color lightColour = Color(1.0f, 1.0f, 1.0f);
	static constexpr unsigned int cloudCount = 20;
	static constexpr int maxDropShadowDistance = 16;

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

	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutStatic();
	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutAnimated();
	static D3D12_INPUT_LAYOUT_DESC GetInputLayoutInstanced();

	std::queue<GameObject> dropShadowMeshes;
	std::queue<AnimatedGameObject> animatedDropShadowMeshes;
	
	Matrix DropShadowMatrix(float planeY);

	template <typename T>
	void DrawBase(Core* core, MeshManager* meshManager, const std::string& shaderName, const T& object, const Matrix& viewProjection, const float& deltaTime = 0);

	template <typename T>
	void DrawBase(Core* core, MeshManager* meshManager, const std::string& shaderName, const std::span<T> objects, const Matrix& viewProjection, const float& deltaTime = 0);

	template <typename T>
	void DrawShadowsBase(Core* core, MeshManager* meshManager, ChunkList* chunkList, const std::string& shaderName, std::queue<T>& dropShadowQueue, const Matrix& viewProjection, const float& deltaTime = 0);
public:
	TextureManager& GetTextures() { return textures; }
	ShaderManager& GetShaders() { return shaders; }

	void Init(Core* core);
	void Update(const std::string& var, const void* data);

	void LoadTextures(Core* core, const std::vector<std::string>& textureFilenames);
	void UpdateWVP(const Matrix& world, const Matrix& viewProjection);
	void UpdateTextures(Core* core, const Color& overlay, const std::vector<std::string> textureFilenames, const std::vector<std::string> normalTextureFilenames);
	void UpdateLighting();
	void UpdateAnimation(AnimatedGameObject& gameObject, const float& deltaTime);
	
	void DrawInstanced(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection);
	void DrawStatic(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection);
	void DrawAnimated(Core* core, MeshManager* meshManager, const std::span<AnimatedGameObject> objects, const Matrix& viewProjection, const float& deltaTime);

	void DrawShadows(Core* core, MeshManager* meshManager, ChunkList* chunkList, const Matrix& viewProjection, const float deltaTime);

	void CreateSkyBox(Core* core, MeshManager* meshManager);
	void DrawSkyBox(Core* core, MeshManager* meshManager, const Matrix& viewProjection, const Vec3& cameraPos);

	void Release();
};