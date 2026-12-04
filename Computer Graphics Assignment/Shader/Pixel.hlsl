Texture2DArray<float4> textures : register(t0);

SamplerState samplerState : register(s0);

struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 WorldPos : WORLDPOS;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : TEXCOORD;
    nointerpolation uint TextureIndex : TEXINDEX;
};

cbuffer Lighting : register(b0) {
    float3 lightDirection;
    float1 ambientLight;
    float4 lightColour;
};

float4 PS(PS_INPUT input) : SV_Target0
{
    float3 N = normalize(input.Normal);
    float3 L = -lightDirection; //surface -> light
    
    float diffuse = saturate(dot(N, L));

    float4 albedo = textures.Sample(samplerState, float3(input.UV, input.TextureIndex));
    
    float3 colour = albedo.rgb * (ambientLight + diffuse * lightColour.rgb);
    float alpha = albedo.a > 0.5 ? 1.0 : 0.0;
    return float4(colour, alpha);
}