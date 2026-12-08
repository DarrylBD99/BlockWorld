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
	ID3D12Fence* fence = nullptr;
	HANDLE eventHandle = INVALID_HANDLE_VALUE;
	UINT64 value = 0;
public:
	void Create(ID3D12Device5* device);
	void Signal(ID3D12CommandQueue* queue);
	void Wait();
	void Release();
};

class Barrier {
public:
	static void Add(ID3D12Resource* res, D3D12_RESOURCE_STATES first, D3D12_RESOURCE_STATES second, ID3D12GraphicsCommandList4* commandList);
};

class DescriptorHeap {
private:
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = {};
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = {};
	unsigned int incrementSize = 0;
	int used = 0;
public:
	D3D12_CPU_DESCRIPTOR_HANDLE GetNextCPUHandle();
	ID3D12DescriptorHeap* heap = nullptr;

	ID3D12DescriptorHeap* const* GetHeap() const { return &heap; }
	void Init(ID3D12Device5* device, int num);

	int GetUsedHeap() const { return used; }
	int GetIncrementSize() const { return incrementSize; }
	D3D12_CPU_DESCRIPTOR_HANDLE& GetCPUHandle() { return cpuHandle; }
	D3D12_GPU_DESCRIPTOR_HANDLE& GetGPUHandle() { return gpuHandle; }
};

class Core {
private:
	static constexpr int bufferCount = 2; // Double Frame Buffer

	int width = 0, height = 0;
	
	// GPU Device and Adapter
	IDXGIAdapter1* adapter = nullptr;
	ID3D12Device5* device = nullptr;

	// Command Queues and SwapChain
	ID3D12CommandQueue* graphicsQueue = nullptr;
	ID3D12CommandQueue* copyQueue = nullptr;
	ID3D12CommandQueue* computeQueue = nullptr;
	IDXGISwapChain3* swapchain = nullptr;

	// Command Allocators and List
	ID3D12CommandAllocator* graphicsCommandAllocator[bufferCount];
	ID3D12GraphicsCommandList4* graphicsCommandList[bufferCount];

	// Back Buffer
	ID3D12DescriptorHeap* backbufferHeap;
	ID3D12Resource** backbuffers;

	// Fences
	GPUFence graphicsQueueFence[bufferCount];

	// Descriptor Heap
	ID3D12DescriptorHeap* dsvHeap = nullptr;
	ID3D12Resource* dsv = nullptr;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;

	// Viewport
	D3D12_VIEWPORT viewport;
	D3D12_RECT scissorRect;

	// Root Signature
	ID3D12RootSignature* rootSignature;

	// Descriptor Heap
	DescriptorHeap srvHeap;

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
	void Release();

	ID3D12Device5* GetDevice() const { return device; }

	void Init(HWND hwnd, const int _width, const int _height);

	void ResetCommandList();
	ID3D12GraphicsCommandList4* GetCommandList() const;
	void RunCommandList();

	void FlushGraphicsQueue();

	void BeginFrame();
	void FinishFrame();

	void WaitForCurrentFrame();

	void UploadTextureArray(ID3D12Resource* textureArrayRes, const D3D12_RESOURCE_DESC& textureDesc, unsigned char** images, const unsigned int textureCount);
	void UploadResource(ID3D12Resource* dstResource, const void* data, unsigned int size, D3D12_RESOURCE_STATES targetState, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* texFootprint = nullptr);
	void BeginRenderPass();

	ID3D12RootSignature* GetRootSignature() const;
	int GetFrameIndex() const;
	DescriptorHeap& GetDescriptorHeap() { return srvHeap; }
};