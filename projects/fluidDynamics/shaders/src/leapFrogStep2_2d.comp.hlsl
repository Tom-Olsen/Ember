#include "computeShaderCommon.hlsli"



cbuffer Values : register(b300, CALL_SET)
{
    float dt;
    float maxVelocity;
};
StructuredBuffer<float2> forceDensityBuffer : register(t100, CALL_SET);
StructuredBuffer<float> densityBuffer : register(t101, CALL_SET);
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
        float2 acceleration = forceDensityBuffer[index] / max(densityBuffer[index], 1e-8f);
        float2 velocity = sourceVelocityBuffer[index] + 1.0f * dt * acceleration;
        float speed = length(velocity);
        if (speed > maxVelocity)
            velocity *= maxVelocity / speed;
        positionBuffer[index] = sourcePositionBuffer[index] + 0.5f * dt * velocity;
        velocityBuffer[index] = velocity;
    }
}