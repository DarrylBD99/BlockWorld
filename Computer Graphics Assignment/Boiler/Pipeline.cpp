#include "Pipeline.hpp"

void PSOManager::CreatePSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout, bool isDropShadow) {
	if (psos.find(name) != psos.end()) return;

	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
	desc.InputLayout = layout;
	desc.pRootSignature = core->GetRootSignature();
	desc.VS = { vs-> GetBufferPointer(), vs -> GetBufferSize() };
	desc.PS = { ps-> GetBufferPointer(), ps -> GetBufferSize() };

	// Rasterizer State
	D3D12_RASTERIZER_DESC rasterDesc = {};
	rasterDesc.FillMode = D3D12_FILL_MODE_SOLID;
	rasterDesc.CullMode = D3D12_CULL_MODE_BACK;
	rasterDesc.FrontCounterClockwise = FALSE;
	rasterDesc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
	rasterDesc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
	rasterDesc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
	rasterDesc.DepthClipEnable = TRUE;
	rasterDesc.MultisampleEnable = FALSE;
	rasterDesc.AntialiasedLineEnable = FALSE;
	rasterDesc.ForcedSampleCount = 0;
	rasterDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
	desc.RasterizerState = rasterDesc;

	// Depth Stencil State
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
	depthStencilDesc.DepthEnable = TRUE;
	depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
	depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
	depthStencilDesc.StencilEnable = FALSE;

	if (isDropShadow) {
		depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		depthStencilDesc.StencilEnable = TRUE;
		depthStencilDesc.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
		depthStencilDesc.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;
		depthStencilDesc.FrontFace = { D3D12_STENCIL_OP_KEEP, D3D12_STENCIL_OP_KEEP, D3D12_STENCIL_OP_INCR_SAT, D3D12_COMPARISON_FUNC_EQUAL };
		depthStencilDesc.BackFace = depthStencilDesc.FrontFace;
	}

	desc.DepthStencilState = depthStencilDesc;

	// Prevent Z-Fighting
	desc.RasterizerState.DepthBias = -16;
	desc.RasterizerState.SlopeScaledDepthBias = -1.0f;

	// Blend State
	D3D12_BLEND_DESC blendDesc = {};
	blendDesc.AlphaToCoverageEnable = FALSE;
	blendDesc.IndependentBlendEnable = FALSE;
	const D3D12_RENDER_TARGET_BLEND_DESC defaultRenderTargetBlend = {
		TRUE , FALSE ,
		D3D12_BLEND_SRC_ALPHA , D3D12_BLEND_INV_SRC_ALPHA , D3D12_BLEND_OP_ADD ,
		D3D12_BLEND_ONE , D3D12_BLEND_ZERO , D3D12_BLEND_OP_ADD ,
		D3D12_LOGIC_OP_NOOP ,
		D3D12_COLOR_WRITE_ENABLE_ALL
	};

	for (int i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; i++) {
		blendDesc.RenderTarget[i] = defaultRenderTargetBlend;
	}
	desc.BlendState = blendDesc;

	// Render Target State and Topology
	desc.SampleMask = UINT_MAX;
	desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	desc.DSVFormat = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
	desc.SampleDesc.Count = 1;

	ID3D12PipelineState* pso;
	HRESULT hr = core->GetDevice()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso));
	if (FAILED(hr)) {
		MessageBoxA(nullptr, "", "Pipeline Creation Failure", 0);
		exit(0);
	}
	psos.insert({ name, pso });
}

void PSOManager::Bind(Core* core, std::string name) {
	core->GetCommandList()->SetPipelineState(psos.at(name));
}

void PSOManager::Release() {
	for (auto it = psos.begin(); it != psos.end();) {
		if (it->second != nullptr) it->second->Release();

		it = psos.erase(it);
	}
}