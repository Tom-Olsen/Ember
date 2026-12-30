#include "vulkanComputeKernel.h"
#include "vulkanComputePipeline.h"
#include "vulkanComputePushConstant.h"
#include "vulkanContext.h"
#include "vulkanMacros.h"
#include <vector>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Public methods:
	// Destructor:
	ComputeKernel::~ComputeKernel()
	{

	}



	// Getters:
	Uint3 ComputeKernel::GetBlockSize() const
	{
		return m_blockSize;
	}
	const emberCommon::ComputeShaderFeatures& ComputeKernel::GetFeatures() const
	{
		return m_features;
	}
	const Pipeline* ComputeKernel::GetPipeline() const
	{
		return m_pPipeline.get();
	}



	// Private methods:
	// Constructor:
	ComputeKernel::ComputeKernel(const std::filesystem::path& computeSpv, const emberCommon::ComputeShaderFeatures& features, const std::string& debugName)
		: Shader(debugName)
		, m_features(features)
	{
		// Load compute shader:
		std::vector<char> computeCode = emberSpirvReflect::ShaderReflection::ReadShaderCode(computeSpv);
		m_shaderReflection.AddShaderStage(VK_SHADER_STAGE_COMPUTE_BIT, computeCode);

		// Prepare pipeline data:
		CreateDescriptorSetLayout();

		// Push constants layout:
		VkPushConstantRange pushConstantRange = {};
		pushConstantRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
		pushConstantRange.offset = 0;
		pushConstantRange.size = sizeof(ComputePushConstant);

		// Pipeline layout:
		VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
		pipelineLayoutCreateInfo.setLayoutCount = static_cast<uint32_t>(m_vkDescriptorSetLayouts.size());
		pipelineLayoutCreateInfo.pSetLayouts = m_vkDescriptorSetLayouts.data();
		pipelineLayoutCreateInfo.pushConstantRangeCount = 1;
		pipelineLayoutCreateInfo.pPushConstantRanges = &pushConstantRange;
		VKA(vkCreatePipelineLayout(Context::GetVkDevice(), &pipelineLayoutCreateInfo,nullptr, &m_vkPipelineLayout));
		NAME_VK_OBJECT(m_vkPipelineLayout, "PipelineLayout_Compute_" + debugName);

		// Get block size:
		m_blockSize = m_shaderReflection.GetComputeStageInfo()->blockSize;

		// Create pipeline:
		m_pPipeline = std::make_unique<ComputePipeline>(m_vkPipelineLayout, computeCode, debugName);
	}
}