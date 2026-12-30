#include "vulkanComputeShader.h"
#include "descriptorSetMacros.h"
#include "vulkanComputeKernel.h"
#include "vulkanDescriptorSetBinding.h"
#include <stdexcept>



namespace vulkanRendererBackend
{
	// Public methods:
	// Destructor:
	ComputeShader::~ComputeShader()
	{
	
	}



	// Getters:
	Uint3 ComputeShader::GetBlockSize() const
	{
		return m_pKernel->GetBlockSize();
	}
	const emberCommon::ComputeShaderFeatures& ComputeShader::GetFeatures() const
	{
		return m_pKernel->GetFeatures();
	}
	emberBackendInterface::IDescriptorSetBinding* ComputeShader::GetShaderDescriptorSetBinding() const
	{
		return static_cast<emberBackendInterface::IDescriptorSetBinding*>(m_pShaderDescriptorSetBinding.get());
	}
	DescriptorSetBinding* ComputeShader::GetDescriptorSetBinding() const
	{
		return m_pShaderDescriptorSetBinding.get();
	}
	ComputeKernel* ComputeShader::GetKernel() const
	{
		return m_pKernel.get();
	}
	const Pipeline* ComputeShader::GetPipeline() const
	{
		return m_pKernel->GetPipeline();
	}
	const VkPipelineLayout& ComputeShader::GetVkPipelineLayout() const
	{
		return m_pKernel->GetVkPipelineLayout();
	}
	const std::string& ComputeShader::GetDebugName() const
	{
		return m_pKernel->GetDebugName();
	}



	// Debugging:
	void ComputeShader::Print() const
	{
		m_pKernel->PrintShaderInfo();
	}



	// Private methods:
	// Constructors:
	ComputeShader::ComputeShader(const std::filesystem::path& computeSpv, const emberCommon::ComputeShaderFeatures& features, const std::string& debugName)
		: m_pKernel(new ComputeKernel(computeSpv, features, debugName))
	{
		m_pShaderDescriptorSetBinding = std::make_unique<DescriptorSetBinding>(static_cast<Shader*>(m_pKernel.get()), SHADER_SET_INDEX, debugName);
	}
	ComputeShader::ComputeShader(const ComputeShader* pSource)
		: m_pKernel(pSource->m_pKernel)
		, m_pShaderDescriptorSetBinding(std::make_unique<DescriptorSetBinding>(*pSource->m_pShaderDescriptorSetBinding, pSource->GetDebugName()))
	{

	}



	// Use management:
	void ComputeShader::AddPendingUse()
	{
		m_pendingUseCount++;
	}
	void ComputeShader::RemovePendingUse()
	{
		if (m_pendingUseCount == 0)
			throw std::runtime_error("ComputeShader::RemovePendingUse() failed. Trying to decrement 0.");
		m_pendingUseCount--;
	}
	bool ComputeShader::HasPendingUse() const
	{
		return m_pendingUseCount > 0;
	}
}