#define PI 3.1415926538

Texture2DArray<float4> textures : register(t0);
SamplerState samplerState : register(s0);

cbuffer PerObject : register(b0) {
    int hasTexture;
    
    float4 colorOverlay;
};

struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    nointerpolation uint TextureIndex : TEXINDEX;
};

float4 PS(PS_INPUT input) : SV_Target0 {
    float4 albedo = hasTexture ? textures.Sample(samplerState, float3(input.UV, input.TextureIndex)) : float4(1.0f, 1.0f, 1.0f, 1.0f);
    clip(albedo.a - 0.5f);
    
    return albedo * colorOverlay;
}