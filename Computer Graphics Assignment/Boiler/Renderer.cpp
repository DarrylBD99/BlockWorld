#include "Renderer.hpp"

D3D12_INPUT_LAYOUT_DESC Renderer::GetInputLayoutStatic() {
	static const D3D12_INPUT_ELEMENT_DESC inputLayout[5] = {
		{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(Vertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	return { inputLayout, 5 };
}

D3D12_INPUT_LAYOUT_DESC Renderer::GetInputLayoutAnimated() {
	static const D3D12_INPUT_ELEMENT_DESC inputLayout[7] = {
		{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "BONEIDS" , 0, DXGI_FORMAT_R32G32B32A32_UINT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "BONEWEIGHTS" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(AnimatedVertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	return { inputLayout, 7 };
}

D3D12_INPUT_LAYOUT_DESC Renderer::GetInputLayoutInstanced() {
	static const D3D12_INPUT_ELEMENT_DESC inputLayout[9] = {
		{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "WORLD" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
		{ "WORLD" , 1, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
		{ "WORLD" , 2, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 32, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
		{ "WORLD" , 3, DXGI_FORMAT_R32G32B32A32_FLOAT , 1, 48, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA , 1 },
		{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(Vertex, textureIndex), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	return { inputLayout, 9 };
}

void Renderer::Init(Core* core) {
	shaders.Load(core, "Instanced", "Shader/Instanced.hlsl", "Shader/Pixel.hlsl", 4);
	psos.CreatePSO(core, "Instanced", shaders.GetVS("Instanced"), shaders.GetPS("Instanced"), GetInputLayoutInstanced());

	shaders.Load(core, "Static", "Shader/Static.hlsl", "Shader/Pixel.hlsl");
	psos.CreatePSO(core, "Static", shaders.GetVS("Static"), shaders.GetPS("Static"), GetInputLayoutStatic());

	shaders.Load(core, "Animated", "Shader/Animated.hlsl", "Shader/Pixel.hlsl");
	psos.CreatePSO(core, "Animated", shaders.GetVS("Animated"), shaders.GetPS("Animated"), GetInputLayoutAnimated());

	shaders.Load(core, "DropShadowStatic", "Shader/Static.hlsl", "Shader/PixelUnshaded.hlsl");
	psos.CreatePSO(core, "DropShadowStatic", shaders.GetVS("DropShadowStatic"), shaders.GetPS("DropShadowStatic"), GetInputLayoutStatic(), true);

	shaders.Load(core, "DropShadowAnimated", "Shader/Animated.hlsl", "Shader/PixelUnshaded.hlsl");
	psos.CreatePSO(core, "DropShadowAnimated", shaders.GetVS("DropShadowAnimated"), shaders.GetPS("DropShadowAnimated"), GetInputLayoutAnimated(), true);

	shaders.Load(core, "Skybox", "Shader/Static.hlsl", "Shader/PixelUnshaded.hlsl");
	psos.CreatePSO(core, "Skybox", shaders.GetVS("Skybox"), shaders.GetPS("Skybox"), GetInputLayoutStatic());
}

void Renderer::Update(const std::string& var, const void* data) {
	shaders.Update("Static", var, data);
	shaders.Update("Animated", var, data);
	shaders.Update("DropShadowStatic", var, data);
	shaders.Update("DropShadowAnimated", var, data);
	shaders.Update("Skybox", var, data);
	shaders.Update("Instanced", var, data);
}

void Renderer::LoadTextures(Core* core, const std::vector<std::string>& textureFilenames) {
	textures.LoadTextures(core, textureFilenames);
}

void Renderer::UpdateWVP(const Matrix& world, const Matrix& viewProjection) {
	Update("World", &world);
	Update("ViewProjection", &viewProjection);
}

void Renderer::UpdateTextures(Core* core, const Color& overlay, const std::vector<std::string> textureFilenames, const std::vector<std::string> normalTextureFilenames) {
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

void Renderer::UpdateLighting() {
	Update("lightDirection", &lightDirection);
	Update("ambientLight", &ambientLight);
	Update("lightColour", &lightColour);
}

void Renderer::UpdateAnimation(AnimatedGameObject& gameObject, const float& deltaTime) {
	gameObject.animationInstance.Update(gameObject.currentAnimation, deltaTime);
	Update("Bones", gameObject.animationInstance.matrices);
}

void Renderer::CreateSkyBox(Core* core, MeshManager* meshManager) {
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

template <typename T>
void Renderer::DrawBase(Core* core, MeshManager* meshManager, const std::string& shaderName, const T& object, const Matrix& viewProjection, const float& deltaTime) {
	static_assert(std::is_base_of_v<GameObject, T>);

	if (!object.visible) return;

	if (object.dropShadow) {
		if constexpr (std::is_base_of_v<AnimatedGameObject, T>) animatedDropShadowMeshes.push(object);
		else dropShadowMeshes.push(object);
	}

	core->BeginRenderPass();
	psos.Bind(core, shaderName);

	UpdateWVP(object.World(), viewProjection);
	UpdateLighting();
	UpdateTextures(core, object.overlay, object.textureFilenames, object.normalTextureFilenames);

	if constexpr (std::is_base_of_v<AnimatedGameObject, T>) {
		UpdateAnimation(object, deltaTime);
	}

	shaders.Apply(core, shaderName);

	Mesh* mesh = meshManager->Get(object.meshName);

	if (mesh == nullptr) return;
	mesh->Draw(core);
}

template <typename T>
void Renderer::DrawBase(Core* core, MeshManager* meshManager, const std::string& shaderName, const std::span<T> objects, const Matrix& viewProjection, const float& deltaTime) {
	static_assert(std::is_base_of_v<GameObject, T>);
	
	core->BeginRenderPass();
	psos.Bind(core, shaderName);

	for (unsigned int i = 0; i < objects.size(); i++) {
		T& object = objects[i];

		if (!object.visible) continue;
		
		if (object.dropShadow) {
			if constexpr (std::is_base_of_v<AnimatedGameObject, T>) animatedDropShadowMeshes.push(object);
			else dropShadowMeshes.push(object);
		}

		UpdateWVP(object.World(), viewProjection);
		UpdateLighting();
		UpdateTextures(core, object.overlay, object.textureFilenames, object.normalTextureFilenames);

		if constexpr (std::is_base_of_v<AnimatedGameObject, T>) {
			UpdateAnimation(object, deltaTime);
		}

		shaders.Apply(core, shaderName);

		Mesh* mesh = meshManager->Get(object.meshName);

		if (mesh == nullptr) continue;
		mesh->Draw(core);
	}
}

void Renderer::DrawInstanced(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
	DrawBase(core, meshManager, "Instanced", objects, viewProjection);
}

void Renderer::DrawSkyBox(Core* core, MeshManager* meshManager, const Matrix& viewProjection, const Vec3& cameraPos) {
	cloudGameObject.position.x = cameraPos.x;
	cloudGameObject.position.z = cameraPos.z;
	skyBoxGameObject.position = cameraPos;

	DrawBase(core, meshManager, "Instanced", cloudGameObject, viewProjection);
	DrawBase(core, meshManager, "Skybox", skyBoxGameObject, viewProjection);
}

void Renderer::DrawStatic(Core* core, MeshManager* meshManager, const std::span<GameObject> objects, const Matrix& viewProjection) {
	DrawBase(core, meshManager, "Static", objects, viewProjection);
}

void Renderer::DrawAnimated(Core* core, MeshManager* meshManager, const std::span<AnimatedGameObject> objects, const Matrix& viewProjection, const float& deltaTime) {
	DrawBase(core, meshManager, "Animated", objects, viewProjection, deltaTime);
}

Matrix Renderer::DropShadowMatrix(float planeY) {
	Matrix T = Matrix::Translate(0.0f, planeY, 0.0f);
	Matrix inverseT = T.invert();
	
	float inverseLightY = 1.0f / lightDirection.y;
	Vec3 light = -lightDirection * inverseLightY;

	Matrix L = Matrix::ShearByY(light.x, light.z);

	Matrix P;
	P.a[1][1] = 0.0f;
	
	return T * P * L * inverseT;
}

template <typename T>
void Renderer::DrawShadowsBase(Core* core, MeshManager* meshManager, ChunkList* chunkList, const std::string& shaderName, std::queue<T>& dropShadowQueue, const Matrix& viewProjection, const float& deltaTime) {
	static_assert(std::is_base_of_v<GameObject, T>);

	core->BeginRenderPass();
	psos.Bind(core, shaderName);

	while (!dropShadowQueue.empty()) {
		T& object = dropShadowQueue.front();

		if (!object.visible) continue;
		
		Vec3 origin = object.position;
		origin.y += 0.1f; // Avoid ray check inside ground block

		Vec3 blockPos, normal;
		Vec3 rayDir = -lightDirection;

		if (chunkList->RayCast(object.position, rayDir, maxDropShadowDistance, &blockPos, &normal) && normal.y > 0.5) {
			float planeY = blockPos.y + 1.01f;

			UpdateWVP(DropShadowMatrix(planeY) * object.World(), viewProjection);
			UpdateTextures(core, Color(0.0f, 0.5f), {}, {});

			if constexpr (std::is_base_of_v<AnimatedGameObject, T>) {
				UpdateAnimation(object, deltaTime);
			}

			shaders.Apply(core, shaderName);

			Mesh* mesh = meshManager->Get(object.meshName);

			if (mesh != nullptr) mesh->Draw(core);
		}

		dropShadowQueue.pop();
	}
}

void Renderer::DrawShadows(Core* core, MeshManager* meshManager, ChunkList* chunkList, const Matrix& viewProjection, const float deltaTime) {
	DrawShadowsBase(core, meshManager, chunkList, "DropShadowStatic", dropShadowMeshes, viewProjection);	
	DrawShadowsBase(core, meshManager, chunkList, "DropShadowAnimated", animatedDropShadowMeshes, viewProjection, deltaTime);
}


void Renderer::Release() {
	textures.Release();
	shaders.Release();
	psos.Release();
}