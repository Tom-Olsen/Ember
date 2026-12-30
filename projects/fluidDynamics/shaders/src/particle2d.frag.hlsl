#include "fragmentShaderCommon.hlsli"



cbuffer SurfaceProperties : register(b300, CALL_SET)
{
    float4 surface_diffuseColor;    // (1.0, 1.0, 1.0)
};



struct FragmentInput
{
    float4 clipPosition : SV_POSITION;  // position in clip space: x,y in [-1,1] z in [0,1]
    float4 vertexColor : COLOR;         // vertex color
    float4 uv : TEXCOORD0;              // texture coordinates
    float3 worldPosition : TEXCOORD1;   // position in world space
    float radius : TEXCOORD2;           // particle radius in world space
};



struct FragmentOutput
{
    float4 color : SV_TARGET;
    float depth : SV_Depth;
};



FragmentOutput main(FragmentInput input)
{
    // Turn square into circle:
    float2 offset = 2.0f * (input.uv.xy - 0.5f);
    float offsetSquared = dot(offset, offset);
    if (offsetSquared > 1.0f)
        discard;

    // Depth of a sphere surface, so overlapping particles do not depend on their draw order:
    float normalDepth = sqrt(1.0f - offsetSquared);
    float3 worldPosition = input.worldPosition - input.radius * Camera_GetForward() * normalDepth;
    float4 clipPosition = mul(camera_worldToClipMatrix, float4(worldPosition, 1.0f));

    float4 color = input.vertexColor * surface_diffuseColor;

    FragmentOutput output;
    output.color = float4(color.rgb, 1.0f);
    output.depth = clipPosition.z / clipPosition.w;
    return output;
}