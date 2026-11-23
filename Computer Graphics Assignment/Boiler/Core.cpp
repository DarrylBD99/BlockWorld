#include "Core.hpp"

void GPUFence::Create(ID3D12Device5* device) {
	device->CreateFence(value, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	eventHandle = CreateEvent(NULL, FALSE, FALSE, NULL);
}

void GPUFence::Signal(ID3D12CommandQueue* queue) {
	queue->Signal(fence, ++value);
}

void GPUFence::Wait() {
	if (fence->GetCompletedValue() >= value) return;

	fence->SetEventOnCompletion(value, eventHandle);
	WaitForSingleObject(eventHandle, INFINITE);
}

GPUFence::~GPUFence() {
	CloseHandle(eventHandle);
	fence->Release();
}

void Barrier::Add(ID3D12Resource* res, D3D12_RESOURCE_STATES first, D3D12_RESOURCE_STATES second, ID3D12GraphicsCommandList4* commandList) {
	D3D12_RESOURCE_BARRIER rb = {};
	rb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	rb.Transition.pResource = res;
	rb.Transition.StateBefore = first;
	rb.Transition.StateAfter = second;
	rb.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	commandList->ResourceBarrier(1, &rb);
}

void Core::RetrieveBestAdapter(IDXGIFactory6* factory) {
	// Get all adapters
	IDXGIAdapter1* adapterf;
	std::vector<IDXGIAdapter1*> adapters;
	int i = 0;

	while (factory->EnumAdapters1(i, &adapterf) != DXGI_ERROR_NOT_FOUND) {
		adapters.push_back(adapterf);
		i++;
	}

	// Find Best Adapter
	long long maxVideoMemory = 0;
	int useAdapterIndex = 0;
	for (int i = 0; i < adapters.size(); i++)
	{
		DXGI_ADAPTER_DESC desc;
		adapters[i]->GetDesc(&desc);
		if (desc.DedicatedVideoMemory > maxVideoMemory) {
			maxVideoMemory = desc.DedicatedVideoMemory;
			useAdapterIndex = i;
		}
	}
	adapter = adapters[useAdapterIndex];
}

void Core::CreateCommandQueue() {
	D3D12_COMMAND_QUEUE_DESC graphicsQueueDesc = {};
	graphicsQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	device->CreateCommandQueue(&graphicsQueueDesc, IID_PPV_ARGS(&graphicsQueue));
	D3D12_COMMAND_QUEUE_DESC copyQueueDesc = {};
	copyQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_COPY;
	device->CreateCommandQueue(&copyQueueDesc, IID_PPV_ARGS(&copyQueue));
	D3D12_COMMAND_QUEUE_DESC computeQueueDesc = {};
	computeQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
	device->CreateCommandQueue(&computeQueueDesc, IID_PPV_ARGS(&computeQueue));
}

void Core::CreateSwapChain(const HWND& hwnd, IDXGIFactory6* factory) {
	DXGI_SWAP_CHAIN_DESC1 scDesc = {};
	scDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scDesc.Width = width;
	scDesc.Height = height;
	scDesc.SampleDesc.Count = 1; // MSAA here
	scDesc.SampleDesc.Quality = 0;
	scDesc.BufferCount = bufferCount;
	scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	
	IDXGISwapChain1* swapChain1;
	factory->CreateSwapChainForHwnd(graphicsQueue, hwnd, &scDesc, NULL, NULL, &swapChain1);
	swapChain1->QueryInterface(&swapchain);
	swapChain1->Release();
	factory->Release();
}

void Core::CreateCommandList(const int frameIndex) {
	device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&graphicsCommandAllocator[frameIndex]));
	device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&graphicsCommandList[frameIndex]));
}

void Core::CreateHeap() {
	D3D12_DESCRIPTOR_HEAP_DESC renderTargetViewHeapDesc = {};
	renderTargetViewHeapDesc.NumDescriptors = bufferCount;
	renderTargetViewHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	device->CreateDescriptorHeap(&renderTargetViewHeapDesc, IID_PPV_ARGS(&backbufferHeap));
}

void Core::GetBackBufferAndCreateView() {
	// Allocate memory for backbuffer array
	backbuffers = new ID3D12Resource * [bufferCount];

	D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle = backbufferHeap->GetCPUDescriptorHandleForHeapStart();
	unsigned int renderTargetViewDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	for (unsigned int i = 0; i < bufferCount; i++) {
		swapchain->GetBuffer(i, IID_PPV_ARGS(&backbuffers[i]));
		D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
		rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
		device->CreateRenderTargetView(backbuffers[i], &rtvDesc, renderTargetViewHandle);
		renderTargetViewHandle.ptr += renderTargetViewDescriptorSize;
	}
}

void Core::CreateDescriptorHead() {
	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc;
	memset(&dsvHeapDesc, 0, sizeof(D3D12_DESCRIPTOR_HEAP_DESC));
	dsvHeapDesc.NumDescriptors = 1;
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap));
	dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
}

void Core::CreateDepthBuffer() {
	// Fill in structs
	D3D12_DEPTH_STENCIL_VIEW_DESC depthStencilDesc = {};
	depthStencilDesc.Format = DXGI_FORMAT_D32_FLOAT;
	depthStencilDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	depthStencilDesc.Flags = D3D12_DSV_FLAG_NONE;
	D3D12_CLEAR_VALUE depthClearValue = {};
	depthClearValue.Format = DXGI_FORMAT_D32_FLOAT;
	depthClearValue.DepthStencil.Depth = 1.0f;
	depthClearValue.DepthStencil.Stencil = 0;

	// Specify memory type to allocate Depth Buffer
	// Want fast on chip memory
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;

	// Specify resource information
	D3D12_RESOURCE_DESC dsvDesc = {};
	dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
	dsvDesc.Width = width;
	dsvDesc.Height = height;
	dsvDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	dsvDesc.DepthOrArraySize = 1;
	dsvDesc.MipLevels = 1;
	dsvDesc.SampleDesc.Count = 1;
	dsvDesc.SampleDesc.Quality = 0;
	dsvDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
	dsvDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

	// Allocate memory for Resource
	device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &dsvDesc,
	D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&dsv));

	// Create DepthStencilView to Resource on descriptor heap
	device->CreateDepthStencilView(dsv, &depthStencilDesc, dsvHandle);
}

void Core::CreateViewport() {
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = (float)width;
	viewport.Height = (float)height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
}

void Core::CreateScissorRect() {
	scissorRect.left = 0;
	scissorRect.top = 0;
	scissorRect.right = width;
	scissorRect.bottom = height;
}

void Core::ResetCommandList() {
	unsigned int frameIndex = swapchain->GetCurrentBackBufferIndex();
	graphicsCommandAllocator[frameIndex]->Reset();
	graphicsCommandList[frameIndex]->Reset(graphicsCommandAllocator[frameIndex], NULL);
}

ID3D12GraphicsCommandList4* Core::GetCommandList() const {
	unsigned int frameIndex = swapchain->GetCurrentBackBufferIndex();
	return graphicsCommandList[frameIndex];
}

void Core::RunCommandList() {
	GetCommandList()->Close();
	ID3D12CommandList* lists[] = { GetCommandList() };
	graphicsQueue->ExecuteCommandLists(1, lists);
}

void Core::Init(HWND hwnd, const int width_, const int height_) {
	width = width_;
	height = height_;

	IDXGIFactory6* factory = NULL;
	CreateDXGIFactory(__uuidof(IDXGIFactory6), (void**)&factory);

	RetrieveBestAdapter(factory);

	// DirectX 12 Device
	D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&device));

	CreateCommandQueue();
	CreateSwapChain(hwnd, factory);

	for (unsigned int i = 0; i < bufferCount; i++) {
		CreateCommandList(i);
		graphicsQueueFence[i].Create(device);
	}

	CreateHeap();
	GetBackBufferAndCreateView();
	CreateDescriptorHead();

	//for (unsigned int i = 0; i < bufferCount; i++) {
	//	graphicsQueueFence[i].Create(device);
	//}

	CreateDepthBuffer();
	CreateViewport();
	CreateScissorRect();
}

void Core::FlushGraphicsQueue() {
	graphicsQueueFence[0].Signal(graphicsQueue);
	graphicsQueueFence[0].Wait();
}

void Core::BeginFrame() {
	unsigned int frameIndex = swapchain->GetCurrentBackBufferIndex();
	graphicsQueueFence[frameIndex].Wait();

	D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle = backbufferHeap -> GetCPUDescriptorHandleForHeapStart();
	unsigned int renderTargetViewDescriptorSize = device -> GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	renderTargetViewHandle.ptr += frameIndex * renderTargetViewDescriptorSize;

	ResetCommandList();
	Barrier::Add(backbuffers[frameIndex], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET, GetCommandList());
	GetCommandList()->OMSetRenderTargets(1, &renderTargetViewHandle, FALSE, &dsvHandle);
	float color[4];
	color[0] = 0;
	color[1] = 0;
	color[2] = 1.0;
	color[3] = 1.0;
	GetCommandList()->ClearRenderTargetView(renderTargetViewHandle, color, 0, NULL);
	GetCommandList()->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
}

void Core::FinishFrame() {
	unsigned int frameIndex = swapchain->GetCurrentBackBufferIndex();
	Barrier::Add(backbuffers[frameIndex], D3D12_RESOURCE_STATE_RENDER_TARGET,
		D3D12_RESOURCE_STATE_PRESENT, GetCommandList());
	RunCommandList();
	graphicsQueueFence[frameIndex].Signal(graphicsQueue);
	swapchain->Present(1, 0);
}