#include "uniforms.hlsli"
#include "lighting.hlsli"
#include "utils.hlsli"

Texture2D<float4> basemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState basemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer FrameUniforms : register(FRAME_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Frame frame;
}

cbuffer LightUniforms : register(LIGHT_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Lights lights;
}

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Material material;
}

struct Input
{
    float2 texcoord : TEXCOORD0;
    float4 position : SV_Position;
};

float4 main(Input input) : SV_Target0
{
    float2 uv = input.texcoord;
    
    if (material.iparams[0] & WAVE)
    {
        uv.x += sin(frame.time + (uv.y * 20.0)) * 0.01;
    }
    
    //pixelate
    if (material.iparams[0] & PIXELATE)
    {
        uv = floor(uv * 10.0) / 10.0;
    }
    
    float3 color = basemap_texture.Sample(basemap_sampler, uv).rgb;
    
    if (material.iparams[0] & INVERT)
    {
        color = float3(1, 1, 1) - color; // Invert the color
    }
    
    //grayscale
    if (material.iparams[0] & GRAYSCALE)
    {
        color = dot(color, float3(0.299, 0.587, 0.114)); // Convert to grayscale using luminance formula))
    }
    
    float avg = (color.r + color.g + color.b) / 3.0;
    color = float3(avg, avg, avg); // Convert to grayscale
    
    //tint
    if (material.iparams[0] & TINT)
    {
        color *= material.baseColor.rgb;
    }
    
    //brightness
    //color *= material.params[1];
    
    if (fmod(input.position.y, 3.0) < 1.0) color *= 0.5; // Darken every third row of pixels
    
    //vignette
    if (material.iparams[0] & VIGNETTE)
    {
        float d = distance(uv, float2(0.5, 0.5));
        color *= 1.0 - smoothstep(0.3, 0.8, d);
    }
    
    //posterize
    if (material.iparams[0] & POSTERIZE)
    {
        float levels = max(2.0, (float) 5);
        color = floor(color * (levels - 1.0) + 0.5) / (levels - 1.0);
    }
    
    
    //grain
    float noise = Random(uv.xy * frame.time);
    color += (noise - 0.5) * 0.25; // Add noise to the color)
    
    return float4(color, 1);
}

