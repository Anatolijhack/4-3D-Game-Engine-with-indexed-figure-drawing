
cbuffer Offset : register(b0)   // было resister
{
    float2 offset;              // было ofsset
};

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR;
};

Texture2D g_texture : register(t0);
SamplerState g_sampler : register(s0);

PSInput VSMain(float4 position : POSITION, float2 uv : TEXCOORD0,float4 color : COLOR)
{
    PSInput result;
    position.xy += offset;
    result.position = position;
    result.color = color;
    result.uv = uv;
   

    return result;
}

float4 PSMain(PSInput input) : SV_TARGET
{
    float4 tex = g_texture.Sample(g_sampler, input.uv);

    return tex * input.color;                    // подкраска градиентом 
}