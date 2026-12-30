#include "vertexShaderCommon.hlsli"



cbuffer Values : register(b301, CALL_SET)
{
    float targetDensity;
    float maxVelocity;
    int colorMode;
};



StructuredBuffer<float2> positionBuffer : register(t100, CALL_SET);
StructuredBuffer<float2> velocityBuffer : register(t101, CALL_SET);
StructuredBuffer<float> densityBuffer : register(t102, CALL_SET);
StructuredBuffer<float2> normalBuffer : register(t103, CALL_SET);
StructuredBuffer<float> curvatureBuffer : register(t104, CALL_SET);



struct VertexInput
{
    uint instanceID : SV_InstanceID;    // Instance ID: System value => built in variable
    float3 position : POSITION;         // position in local/model sapce
    float4 vertexColor : COLOR;         // vertex color
    float4 uv : TEXCOORD0;
};

struct VertexOutput
{
    float4 clipPosition : SV_POSITION;  // position in clip space: x,y in [-1,1] z in [0,1]
    float4 vertexColor : COLOR;         // vertex color
    float4 uv : TEXCOORD0;              // texture coordinates
    float3 worldPosition : TEXCOORD1;   // position in world space
    float radius : TEXCOORD2;           // particle radius in world space
};



VertexOutput main(VertexInput input)
{
    float4 pos = float4(input.position, 1.0f);
    float4x4 localToWorldMatrix = model_localToWorldMatrix;
    if (pc.instanceCount != 0 && input.instanceID < pc.instanceCount)
    {
        float4x4 positionMatrix = mathLinAlg_Translate(float3(positionBuffer[input.instanceID].xy, 0));
        localToWorldMatrix = mul(model_localToWorldMatrix, positionMatrix);
    }
    
    float4 color = input.vertexColor;
    // Color by density:
    if (colorMode == 0 && pc.instanceCount != 0 && input.instanceID < pc.instanceCount)
    {
        float t = (densityBuffer[input.instanceID] - targetDensity) / targetDensity;
        float t0 = clamp(t, 0.0f, 1.0f);
        float t1 = clamp(t - 1.0f, 0.0f, 1.0f);
        float4 colorA = t0 * float4(1, 1, 1, 1) + (1.0f - t0) * float4(0, 0, 1, 1);
        float4 colorB = t1 * float4(1, 0, 0, 1) + (1.0f - t1) * float4(1, 1, 1, 1);
        color *= (t < 1.0f) ? colorA : colorB;
    }
    // Color by velocity:
    if (colorMode == 1 && pc.instanceCount != 0 && input.instanceID < pc.instanceCount)
    {
        float t = length(velocityBuffer[input.instanceID]) / maxVelocity;
        float t0 = 2.0f * t;
        float t1 = abs(2.0f * t - 1.0f);
        float4 colorA = t0 * float4(1, 1, 1, 1) + (1.0f - t0) * float4(0, 0, 1, 1);
        float4 colorB = t1 * float4(1, 0, 0, 1) + (1.0f - t1) * float4(1, 1, 1, 1);
        color *= (t < 0.5f) ? colorA : colorB;
    }
    // Color by normal:
    if (colorMode == 2 && pc.instanceCount != 0 && input.instanceID < pc.instanceCount)
    {
        color *= float4(normalBuffer[input.instanceID], 0, 1);
    }
    // Color by curvature:
    if (colorMode == 3 && pc.instanceCount != 0 && input.instanceID < pc.instanceCount)
    {
        color *= (0.5f + curvatureBuffer[input.instanceID]) * float4(0, 0, 1, 1);
    }
    
    // All corners of the quad have the same distance to its center, sqrt(2) times the radius:
    float radius = length(mul(localToWorldMatrix, float4(input.position, 0.0f)).xyz) * math_SQRT2_INV;

    VertexOutput output;
    output.worldPosition = mul(localToWorldMatrix, pos).xyz;
    output.clipPosition = mul(camera_worldToClipMatrix, float4(output.worldPosition, 1.0f));
    output.vertexColor = color;
    output.uv = input.uv;
    output.radius = radius;
    return output;
}