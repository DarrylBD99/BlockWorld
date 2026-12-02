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

cbuffer bufferName : register(b0) {
    float time;
    float2 lights[4];
};

//float dist(float2 screenspace_pos, float2 light) {
//    return (length(screenspace_pos - light) / (50.0 * abs(cos(time))));
//}

//float4 PS(PS_INPUT input) : SV_Target0 {
//    float3 accumulated = float3(0, 0, 0);
//    for (unsigned int i = 0; i < 4; i++)
//    {
//        accumulated += 1.0 / dist(input.Pos.xy, lights[i]);
//    }
//    accumulated *= input.Colour;
//    return float4(accumulated, 1.0);
//}

float4 PS(PS_INPUT input) : SV_Target0 {
    float4 albedo = textures.Sample(samplerState, float3(input.UV, input.TextureIndex));
    
    float alpha = albedo.a > 0.5 ? 1.0 : 0.0;
    return float4(albedo.rgb, alpha);
}