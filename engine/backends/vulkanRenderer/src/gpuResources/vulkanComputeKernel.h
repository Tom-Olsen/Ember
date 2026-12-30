#pragma once
#include "commonComputeShaderFeatures.h"
#include "emberMath.h"
#include "vulkanRendererExport.h"
#include "vulkanShader.h"
#include <filesystem>
#include <memory>
#include <string>



namespace vulkanRendererBackend
{
	// Forward declarations:
	class ComputeShader;
	class Pipeline;



	/// <summary>
	/// The part of a compute shader that never changes: compiled code, layouts and pipeline.
	/// All ComputeShaders created from the same asset share one ComputeKernel.
	/// </summary>
	class VULKAN_RENDERER_API ComputeKernel : public Shader
	{
		// Friends:
		friend class ComputeShader;

	private: // Members:
		Uint3 m_blockSize;
		emberCommon::ComputeShaderFeatures m_features;
		std::unique_ptr<Pipeline> m_pPipeline;

	public: // Methods:
		// Destructor:
		~ComputeKernel();

		// Non-copyable:
		ComputeKernel(const ComputeKernel&) = delete;
		ComputeKernel& operator=(const ComputeKernel&) = delete;

		// Movable:
		ComputeKernel(ComputeKernel&& other) = delete;
		ComputeKernel& operator=(ComputeKernel&& other) = delete;

		// Getters:
		Uint3 GetBlockSize() const;
		const emberCommon::ComputeShaderFeatures& GetFeatures() const;
		const Pipeline* GetPipeline() const;

	private: // Methods:
		// Constructor:
		ComputeKernel(const std::filesystem::path& computeSpv, const emberCommon::ComputeShaderFeatures& features, const std::string& debugName);
	};
}