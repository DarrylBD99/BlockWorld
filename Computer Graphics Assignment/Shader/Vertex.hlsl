cbuffer PerObject : register(b0) {
    row_major float4x4 World;
    row_major float4x4 ViewProjection;
    
};

struct VS_INPUT {
    float3 Pos : POSITION;
    float3 Normal : NORMAL;
    float2 UV : TEXCOORD;
};

struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 WorldPos : WORLDPOS;
    float3 Normal : NORMAL;
    float2 UV : TEXCOORD;
};

PS_INPUT VS(VS_INPUT input) {
    PS_INPUT output;
    
    float4 worldPos = mul(World, float4(input.Pos, 1.0));
    output.Pos = mul(ViewProjection, worldPos);
    output.WorldPos = worldPos.xyz;
    
    output.Normal = mul((float3x3)World, input.Normal);
    return output;
}