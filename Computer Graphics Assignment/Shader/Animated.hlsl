Texture2DArray<float4> textures : register(t0);
SamplerState samplerState : register(s0);

struct VS_INPUT {
    float3 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    uint4 BoneIDs : BONEIDS;
    float4 BoneWeights : BONEWEIGHTS;
    uint TextureIndex : TEXINDEX;
};

struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 WorldPos : WORLDPOS;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    nointerpolation uint TextureIndex : TEXINDEX;
};

cbuffer PerObject : register(b0) {
    row_major float4x4 World;
    row_major float4x4 ViewProjection;
    row_major float4x4 Bones[256];
};

cbuffer Lighting : register(b0)
{
    float3 lightDirection;
    float1 ambientLight;
    float4 lightColour;
};

PS_INPUT VS(VS_INPUT input) {
    PS_INPUT output;
    
    float4x4 transform = Bones[input.BoneIDs[0]] * input.BoneWeights[0];
    transform += Bones[input.BoneIDs[1]] * input.BoneWeights[1];
    transform += Bones[input.BoneIDs[2]] * input.BoneWeights[2];
    transform += Bones[input.BoneIDs[3]] * input.BoneWeights[3];
    
    
    float4 worldPos = mul(transform, float4(input.Pos, 1.0));
    worldPos = mul(World, worldPos);
    
    output.WorldPos = worldPos.xyz;
    output.Pos = mul(ViewProjection, worldPos);
    
    output.Normal = mul((float3x3) transform, input.Normal);
    output.Normal = mul((float3x3) World, output.Normal);
    output.Normal = normalize(output.Normal);

    output.Tangent.xyz = mul((float3x3) transform, input.Tangent.xyz);
    output.Tangent.xyz = mul((float3x3) World, output.Tangent.xyz);
    output.Tangent.xyz = normalize(output.Tangent.xyz);
    output.Tangent.w = input.Tangent.w;

    output.UV = input.UV;
    output.TextureIndex = input.TextureIndex;
    
    return output;
}

float4 PS(PS_INPUT input) : SV_Target0 {
    float3 N = normalize(input.Normal);
    float3 L = -lightDirection; //surface -> light
    
    float diffuse = saturate(dot(N, L));

    float4 albedo = textures.Sample(samplerState, float3(input.UV, input.TextureIndex));
    
    float3 colour = albedo.rgb * (ambientLight + diffuse * lightColour.rgb);
    float alpha = albedo.a > 0.5 ? 1.0 : 0.0;
    return float4(colour, alpha);
}