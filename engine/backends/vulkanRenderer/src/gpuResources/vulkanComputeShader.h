#pragma once
#include "iComputeShader.h"
#include "commonComputeShaderFeatures.h"
#include "emberMath.h"
#include "vulkanRendererExport.h"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Forward declarations:
	class ComputeKernel;
	class ComputeQueue;
	class DescriptorSetBinding;
	class GpuResourceFactory;
	class Pipeline;
	class Renderer;



	/// <summary>
	/// A ComputeKernel together with its own SHADER_SET bindings.
	/// </summary>
	class VULKAN_RENDERER_API ComputeShader : public emberBackendInterface::IComputeShader
	{
		// Friends:
		friend class ComputeQueue;
		friend class GpuResourceFactory;
		friend class Renderer;

	private: // Members:
		std::shared_ptr<ComputeKernel> m_pKernel;
		std::unique_ptr<DescriptorSetBinding> m_pShaderDescriptorSetBinding;
		uint32_t m_pendingUseCount = 0;

	public: // Methods:
		// Destructor:
		~ComputeShader();

		// Non-copyable:
		ComputeShader(const ComputeShader&) = delete;
		ComputeShader& operator=(const ComputeShader&) = delete;

		// Movable:
		ComputeShader(ComputeShader&& other) = delete;
		ComputeShader& operator=(ComputeShader&& other) = delete;

		// Getters:
		Uint3 GetBlockSize() const override;
		const emberCommon::ComputeShaderFeatures& GetFeatures() const;
		emberBackendInterface::IDescriptorSetBinding* GetShaderDescriptorSetBinding() const override;
		DescriptorSetBinding* GetDescriptorSetBinding() const;
		ComputeKernel* GetKernel() const;
		const Pipeline* GetPipeline() const;
		const VkPipelineLayout& GetVkPipelineLayout() const;
		const std::string& GetDebugName() const;

		// Debugging:
		void Print() const override;

	private: // Methods:
		// Constructors:
		ComputeShader(const std::filesystem::path& computeSpv, const emberCommon::ComputeShaderFeatures& features, const std::string& debugName);
		explicit ComputeShader(const ComputeShader* pSource);	// shares the kernel of the source and copies its bindings.

		// Use management:
		void AddPendingUse();
		void RemovePendingUse();
		bool HasPendingUse() const;
	};
}