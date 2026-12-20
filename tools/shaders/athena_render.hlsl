struct AthenaVertex
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
    uint color : COLOR0;
};

struct AthenaFragment
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    nointerpolation uint color : COLOR0;
};

cbuffer AthenaViewport : register(b0)
{
    float2 viewport_size : packoffset(c0.x);
    float2 viewport_inv : packoffset(c0.z);
};

cbuffer AthenaMode : register(b1)
{
    uint mode : packoffset(c0.x);
    uint3 mode_padding : packoffset(c0.y);
};

Texture2D source_texture : register(t0);
SamplerState source_sampler : register(s0);

AthenaFragment athena_vs(AthenaVertex input)
{
    AthenaFragment output;
    output.position = float4(
        input.position.x * viewport_inv.x - 1.0f,
        1.0f - input.position.y * viewport_inv.y,
        0.0f,
        1.0f);
    output.uv = input.uv;
    output.color = input.color;
    return output;
}

float4 athena_ps(AthenaFragment input) : SV_Target
{
    const float4 source = source_texture.Sample(source_sampler, input.uv);
    const uint packed_color = input.color;
    const float4 tint = float4(
        ((packed_color >> 24u) & 255u) / 255.0f,
        ((packed_color >> 16u) & 255u) / 255.0f,
        ((packed_color >> 8u) & 255u) / 255.0f,
        (packed_color & 255u) / 255.0f);
    if (mode == 2u)
    {
        return float4(1.0f, 1.0f, 1.0f, source.r) * tint;
    }
    return source * tint;
}
