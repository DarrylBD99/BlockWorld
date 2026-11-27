#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <vector>

#pragma comment (lib, "d3d12")
#pragma comment (lib, "dxgi")
#pragma comment (lib, "d3dcompiler.lib")

class GPUFence {
private:
	ID3D12Fence* fence;
	HANDLE eventHandle;
	UINT64 value = 0;
public:
	void Create(ID3D12Device5* device);
	void Signal(ID3D12CommandQueue* queue);
	void Wait();
	~GPUFence();
};

class Barrier {
public:
	static void Add(ID3D12Resource* res, D3D12_RESOURCE_STATES first, D3D12_RESOURCE_STATES second, ID3D12GraphicsCommandList4* commandList);
};

class Core {
private:
	static constexpr int bufferCount = 2; // Double Frame Buffer

	int width, height;
	
	// GPU Device and Adapter
	IDXGIAdapter1* adapter;
	ID3D12Device5* device;

	// Command Queues and SwapChain
	ID3D12CommandQueue* graphicsQueue;
	ID3D12CommandQueue* copyQueue;
	ID3D12CommandQueue* computeQueue;
	IDXGISwapChain3* swapchain;

	// Command Allocators and List
	ID3D12CommandAllocator* graphicsCommandAllocator[bufferCount];
	ID3D12GraphicsCommandList4* graphicsCommandList[bufferCount];

	// Back Buffer
	ID3D12DescriptorHeap* backbufferHeap;
	ID3D12Resource** backbuffers;

	// Fences
	GPUFence graphicsQueueFence[bufferCount];

	// Descriptor Heap
	ID3D12DescriptorHeap* dsvHeap;
	ID3D12Resource* dsv;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;

	// Viewport
	D3D12_VIEWPORT viewport;
	D3D12_RECT scissorRect;

	// Root Signature
	ID3D12RootSignature* rootSignature;

	void RetrieveBestAdapter(IDXGIFactory6* factory);
	void CreateCommandQueue();

	void CreateSwapChain(const HWND& hwnd, IDXGIFactory6* factory);

	void CreateCommandList(const int frameIndex);
	void CreateHeap();
	void GetBackBufferAndCreateView();

	void CreateDescriptorHead();
	void CreateDepthBuffer();

	void CreateViewport();
	void CreateScissorRect();

	void CreateRootSignature();

public:
	~Core() {
		if (rootSignature != nullptr)
			rootSignature->Release();
		
		for (unsigned int i = 0; i < bufferCount; i++) {
			if (graphicsCommandList[i] != nullptr)
				graphicsCommandList[i]->Release();
			if (graphicsCommandAllocator[i] != nullptr)
				graphicsCommandAllocator[i]->Release();
		}

		if (swapchain != nullptr)
			swapchain->Release();
		if (computeQueue != nullptr)
			computeQueue->Release();
		if (copyQueue != nullptr)
			copyQueue->Release();
		if (graphicsQueue != nullptr)
			graphicsQueue->Release();
		if (device != nullptr)
			device->Release();
	}

	ID3D12Device5* GetDevice() const { return device; }

	void Init(HWND hwnd, const int _width, const int _height);

	void ResetCommandList();
	ID3D12GraphicsCommandList4* GetCommandList() const;
	void RunCommandList();

	void FlushGraphicsQueue();

	void BeginFrame();
	void FinishFrame();

	void UploadResource(ID3D12Resource* dstResource, const void* data, unsigned int size, D3D12_RESOURCE_STATES targetState, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* texFootprint = NULL);
	void BeginRenderPass();

	ID3D12RootSignature* GetRootSignature() const;
	int GetFrameIndex() const;
};

class ConstantBuffer {
private:
	ID3D12Resource* constantBuffer;
	unsigned char* buffer;
	unsigned int cbSizeInBytes;
public:
	void Init(Core* core, unsigned int sizeInBytes, int frames);
	void Update(void* data, unsigned int sizeInBytes, int frame);
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUAddress(int frame);
};