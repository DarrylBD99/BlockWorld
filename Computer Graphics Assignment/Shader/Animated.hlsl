#define PI 3.1415926538

Texture2DArray<float4> textures : register(t0);
Texture2DArray<float4> normalTextures : register(t1);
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
    
    int hasTexture;
    int hasNormalMap;
    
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
    float4 albedo = hasTexture ? textures.Sample(samplerState, float3(input.UV, input.TextureIndex)) : float4(1.0f, 1.0f, 1.0f, 1.0f);
    clip(albedo.a - 0.5f);
    
    float3 normal = normalize(input.Normal);
    float3 tangent = normalize(input.Tangent.xyz);
    float3 binormal = normalize(cross(input.Normal, tangent));
    binormal = input.Tangent.w * binormal;
    
    float3x3 TBN = float3x3(tangent, binormal, normal);
    
    float3 normapMap = hasNormalMap ? normalTextures.Sample(samplerState, float3(input.UV, input.TextureIndex)).rgb : float3(0.5f, 0.5f, 1.0f);
    normapMap = normapMap * 2.0f - 1.0f;
    
    float3 light = mul(normalize(lightDirection), transpose(TBN));
    float3 ambient = albedo.rgb * ambientLight;
    float3 diffuse = (albedo.rgb / PI) * dot(normapMap, light) * lightColour.rgb;
    
    float3 colour = ambient + diffuse;
    return float4(colour, 1.0f);
}