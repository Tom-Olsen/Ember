#include "computeShaderCommon.hlsli"
#include "hashGridFunctions2d.hlsli"
#include "smoothingKernals2d.hlsli"



cbuffer Values : register(b300, CALL_SET)
{
    // particleCount = pc.threadCount.x
    uint hashGridSize; // ~2*particleCount
    uint useHashGridOptimization;
    float effectRadius;
    float mass;
};
StructuredBuffer<uint> cellKeyBuffer : register(t100, CALL_SET);
StructuredBuffer<uint> startIndexBuffer : register(t101, CALL_SET);
StructuredBuffer<float2> positionBuffer : register(t102, CALL_SET);
StructuredBuffer<float> densityBuffer : register(t103, CALL_SET);
RWStructuredBuffer<float2> normalBuffer : register(u200, CALL_SET);
RWStructuredBuffer<float> curvatureBuffer : register(u201, CALL_SET);



[numthreads(128, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    uint index = threadID.x;
    if (index < pc.threadCount.x)
    {
        float2 normal = 0;
        float curvature = 0;
        float2 particlePos = positionBuffer[index];
        if (useHashGridOptimization)
        {
            int2 particleCell = HashGrid2d_Cell(particlePos, effectRadius);
            for (uint i = 0; i < 9; i++)
            {
                int2 neighbourCell = particleCell + offsets[i];
                uint cellKey = HashGrid2d_GetCellKey(neighbourCell, hashGridSize);
                uint otherIndex = HashGrid2d_GetStartIndex(neighbourCell, hashGridSize, startIndexBuffer);

				// Skip empty cells:
                if (otherIndex == uint(-1) || otherIndex >= pc.threadCount.x)
                    continue;

                while (otherIndex < pc.threadCount.x && cellKeyBuffer[otherIndex] == cellKey)
                {
                    // Skip self interaction:
                    if (otherIndex == index)
                    {
                        otherIndex++;
                        continue;
                    }

                    float2 otherPos = positionBuffer[otherIndex];
                    float2 offset = particlePos - otherPos;
                    float r = length(offset);
                    if (r < effectRadius && r > 1e-8f)
                    {
                        float2 dir = offset / r;
                        float c = mass / densityBuffer[otherIndex];
                        normal += c * SmoothingKernal_DPoly6(r, dir, effectRadius);
                        curvature -= c * SmoothingKernal_DDPoly6(r, effectRadius);
                    }
                    otherIndex++;
                }
            }
            float normalLength = length(normal);
            if (normalLength > 1e-3f)
                curvature /= normalLength;
            else
                curvature = 0;
        }
        else
        {
            for (uint i = 0; i < pc.threadCount.x; i++)
            {
                // Skip self interaction:
                if (i == index)
                    continue;

                float2 offset = particlePos - positionBuffer[i];
                float r = length(offset);
                if (r < effectRadius && r > 1e-8f)
                {
                    float2 dir = offset / r;
                    float c = mass / densityBuffer[i];
                    normal += c * SmoothingKernal_DPoly6(r, dir, effectRadius);
                    curvature -= c * SmoothingKernal_DDPoly6(r, effectRadius);
                }
            };
            float normalLength = length(normal);
            if (normalLength > 1e-3f)
                curvature /= normalLength;
            else
                curvature = 0;
        }
        normalBuffer[index] = normal;
        curvatureBuffer[index] = curvature;
    }
}