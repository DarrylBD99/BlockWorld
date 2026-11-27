struct PS_INPUT {
    float4 Pos : SV_POSITION;
    float3 Colour : COLOUR;
};

cbuffer bufferName : register(b0) {
    float time;
};

float4 PS(PS_INPUT input) : SV_Target0 {
    return float4(input.Colour * abs(sin(time)), 1.0);
}