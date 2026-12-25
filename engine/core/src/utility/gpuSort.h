#pragma once
#include "emberCoreExport.h"
#include "bufferTyped.h"
#include "compute.h"
#include "computeShader.h"



namespace emberCore
{
    /// <summary>
    /// Sorts given Buffer in ascending order using bitonic sort.
    /// Sort/ApplyPermutation customization requires custom shaders: localBitonicSort<T>, bigFlip<T>, bigDisperse<T>, localDisperse<T>, applyPermutation<T>.
    /// Simply copy paste existing compute shaders and modify dataBuffer type and CompareAndSwap function to your liking.
    /// </summary>
    template <typename T>
    class EMBER_CORE_API GpuSort
    {
    private: // Members
        static bool s_isInitialized;
        // Bitonic sort compute shaders:
        static ComputeShader s_localBitonicSortComputeShader;
        static ComputeShader s_bigFlipComputeShader;
        static ComputeShader s_bigDisperseComputeShader;
        static ComputeShader s_localDisperseComputeShader;
        // Bitonic permutation sort compute shaders:
        static ComputeShader s_localBitonicSortPermutationComputeShader;
        static ComputeShader s_bigFlipPermutationComputeShader;
        static ComputeShader s_bigDispersePermutationComputeShader;
        static ComputeShader s_localDispersePermutationComputeShader;
        // Other compute shaders:
        static ComputeShader s_initIndexBufferComputeShader;
        static ComputeShader s_applyPermutationComputeShader;
        static ComputeShader s_invertPermutationComputeShader;

    public: // Methods:
	    // Initialization/Cleanup:
        static void Init();
        static void Clear();

        // Dispatches:
        static void Sort(ComputeType computeType, BufferTyped<T> buffer, uint32_t sessionID = -1);
        static void SortPermutation(ComputeType computeType, BufferTyped<T> buffer, BufferTyped<uint32_t> permutationBuffer, uint32_t sessionID = -1);
        static void ApplyPermutation(ComputeType computeType, BufferTyped<uint32_t> permutationBuffer, BufferTyped<T> inBuffer, BufferTyped<T> outBuffer, uint32_t sessionID = -1);
        static void InvertPermutation(ComputeType computeType, BufferTyped<uint32_t> permutationBuffer, BufferTyped<uint32_t> inversePermutationBuffer, uint32_t sessionID = -1);

        // Dispatch and wait:
        static void SortAndWait(BufferTyped<T> buffer);
        static void SortPermutationAndWait(BufferTyped<T> buffer, BufferTyped<uint32_t> permutationBuffer);
        static void ApplyPermutationAndWait(BufferTyped<uint32_t> permutationBuffer, BufferTyped<T> inBuffer, BufferTyped<T> outBuffer);
        static void InvertPermutationAndWait(BufferTyped<uint32_t> permutationBuffer, BufferTyped<uint32_t> inversePermutationBuffer);

    private: // Methods
        // Delete all constructors:
        GpuSort() = delete;
        GpuSort(const GpuSort&) = delete;
        GpuSort& operator=(const GpuSort&) = delete;
        GpuSort(GpuSort&&) = delete;
        GpuSort& operator=(GpuSort&&) = delete;
        ~GpuSort() = delete;
    };
}