struct VS_INPUT {
    float3 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    row_major float4x4 World : WORLD;
    uint TextureIndex : TEXINDEX;
};

struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    nointerpolation uint TextureIndex : TEXINDEX;
};

cbuffer PerObject : register(b0) {
    row_major float4x4 World;
    row_major float4x4 ViewProjection;
};

PS_INPUT VS(VS_INPUT input) {
    PS_INPUT output;
    float4 worldPos = mul(input.World, float4(input.Pos, 1.0));
    worldPos = mul(World, worldPos);
    output.Pos = mul(ViewProjection, worldPos);
    
    output.Normal = mul((float3x3) input.World, input.Normal);
    output.Normal = normalize(output.Normal);

    output.Tangent.xyz = mul((float3x3) input.World, input.Tangent.xyz);
    output.Tangent.xyz = normalize(output.Tangent.xyz);
    output.Tangent.w = input.Tangent.w;

    output.UV = input.UV;
    output.TextureIndex = input.TextureIndex;
    
    return output;
}