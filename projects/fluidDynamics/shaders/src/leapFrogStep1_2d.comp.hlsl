#include "computeShaderCommon.hlsli"



cbuffer Values : register(b300, CALL_SET)
{
    float dt;
};
StructuredBuffer<float2> sourcePositionBuffer : register(t102, CALL_SET);
StructuredBuffer<float2> sourceVelocityBuffer : register(t103, CALL_SET);
RWStructuredBuffer<float2> positionBuffer : register(u200, CALL_SET);
RWStructuredBuffer<float2> velocityBuffer : register(u201, CALL_SET);



[numthreads(128, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    uint index = threadID.x;
    if (index < pc.threadCount.x)
    {
        positionBuffer[index] = sourcePositionBuffer[index] + 0.5f * dt * sourceVelocityBuffer[index];
        velocityBuffer[index] = sourceVelocityBuffer[index];
    }
}