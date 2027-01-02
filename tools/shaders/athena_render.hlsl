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

struct AthenaPixelInput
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
Texture2D destination_texture : register(t1);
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

float4 athena_ps(AthenaPixelInput input) : SV_Target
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
    if (mode == 7u)
    {
        if (input.uv.x < 0.0f || input.uv.y < 0.0f || input.uv.y >= 1.0f) discard;
        const float4 destination = destination_texture.Load(int3((int2)input.position.xy, 0));
        const float4 covered = source * float4(tint.rgb * tint.a, tint.a) + destination * (1.0f - tint.a);
        return float4(floor(covered.rgb * 255.0f + 0.00001f) / 255.0f, 1.0f);
    }
    return source * tint;
}
