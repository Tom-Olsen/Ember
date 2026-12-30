#include "vulkanDescriptorSetBinding.h"
#include "descriptorSetMacros.h"
#include "emberMath.h"
#include "logger.h"
#include "shaderReflection.h"
#include "vmaBuffer.h"
#include "vmaImage.h"
#include "vulkanBuffer.h"
#include "vulkanContext.h"
#include "vulkanDefaultGpuResources.h"
#include "vulkanDepthTexture2dArray.h"
#include "vulkanDescriptorTypeToString.h"
#include "vulkanGarbageCollector.h"
#include "vulkanLogicalDevice.h"
#include "vulkanMacros.h"
#include "vulkanMesh.h"
#include "vulkanPipeline.h"
#include "vulkanRenderPassManager.h"
#include "vulkanSampleTexture2d.h"
#include "vulkanSampleTexture3d.h"
#include "vulkanSampleTextureCube.h"
#include "vulkanShader.h"
#include "vulkanShadowRenderPass.h"
#include "vulkanStorageBuffer.h"
#include "vulkanStorageTexture2d.h"
#include "vulkanStorageTexture3d.h"
#include "vulkanTexture.h"
#include "vulkanTexture2d.h"
#include "vulkanTexture3d.h"
#include "vulkanTextureCube.h"
#include <assert.h>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Public methods:
	// Constructor/Destructor:
	DescriptorSetBinding::DescriptorSetBinding(Shader* pShader, uint32_t setIndex, const std::string& debugName)
		: m_setIndex(setIndex), m_generation(0), m_debugName(debugName)
	{
		if (pShader == nullptr)
			throw std::runtime_error("DescriptorSetBinding::DescriptorSetBinding(...) failed. Shader is nullptr.");
		m_shaderHandle = ShaderHandle(*pShader);

		// Create resource bindings and uniform buffer update logic for each frameInFlight:
		m_textureMaps = std::vector<std::unordered_map<uint32_t, TextureBinding>>(Context::GetFramesInFlight());
		m_bufferMaps = std::vector<std::unordered_map<uint32_t, BufferBinding>>(Context::GetFramesInFlight());
		m_uniformBufferMap = std::unordered_map<uint32_t, UniformBufferBinding>();
		m_dirtyTextureBindings = std::vector<std::unordered_set<uint32_t>>(Context::GetFramesInFlight());
		m_dirtyBufferBindings = std::vector<std::unordered_set<uint32_t>>(Context::GetFramesInFlight());
        
		// Initialize all resource bindings:
		const emberSpirvReflect::DescriptorSetReflection& descriptorSetReflection = pShader->GetShaderReflection().GetDescriptorSetReflection(m_setIndex);
		for (uint32_t frameIndex = 0; frameIndex < Context::GetFramesInFlight(); frameIndex++)
		{
            for (const emberSpirvReflect::DescriptorReflection& descriptorReflection : descriptorSetReflection.GetDescriptorReflections())
			{
				const std::string& name = descriptorReflection.GetName();
				VkDescriptorType descriptorType = static_cast<VkDescriptorType>(descriptorReflection.GetDescriptorType());
				uint32_t binding = descriptorReflection.GetBinding();
				if (frameIndex == 0)
				{
					m_bindingIndices.emplace(name, binding);
					m_bindingNames.emplace(binding, name);
				}

				if (descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
					InitUniformBufferBinding(binding, descriptorReflection.GetUniformBufferDescriptor()->bufferLayout);
				else if (descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)
				{
					VkImageViewType viewType = static_cast<VkImageViewType>(descriptorReflection.GetImageDescriptor()->imageViewType);
					if (viewType == VK_IMAGE_VIEW_TYPE_1D) throw std::runtime_error("Initialization for sampling Texture1d descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_2D) InitTextureBinding(frameIndex, binding, static_cast<Texture*>(DefaultGpuResources::Get().GetDefaultSampleTexture2d()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_3D) InitTextureBinding(frameIndex, binding, static_cast<Texture*>(DefaultGpuResources::Get().GetDefaultSampleTexture3d()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_CUBE) InitTextureBinding(frameIndex, binding, static_cast<Texture*>(DefaultGpuResources::Get().GetDefaultSampleTextureCube()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_1D_ARRAY) throw std::runtime_error("Initialization for sampling Texture1dArray descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_2D_ARRAY) InitTextureBinding(frameIndex, binding, static_cast<Texture*>(DefaultGpuResources::Get().GetDefaultDepthTexture2dArray()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY) throw std::runtime_error("Initialization for sampling CubeTextureArray descriptorSet not implemented yet!");
				}
				else if (descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
				{
					VkImageViewType viewType = static_cast<VkImageViewType>(descriptorReflection.GetImageDescriptor()->imageViewType);
					if (viewType == VK_IMAGE_VIEW_TYPE_1D) throw std::runtime_error("Initialization for storage Texture1d descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_2D) InitTextureBinding(frameIndex, binding, static_cast<Texture2d*>(DefaultGpuResources::Get().GetDefaultStorageTexture2d()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_3D) InitTextureBinding(frameIndex, binding, static_cast<Texture3d*>(DefaultGpuResources::Get().GetDefaultStorageTexture3d()), descriptorType);
					else if (viewType == VK_IMAGE_VIEW_TYPE_CUBE) throw std::runtime_error("Initialization for storage CubeTexture descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_1D_ARRAY) throw std::runtime_error("Initialization storage for Texture1dArray descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_2D_ARRAY) throw std::runtime_error("Initialization storage for Texture2dArray descriptorSet not implemented yet!");
					else if (viewType == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY) throw std::runtime_error("Initialization storage for CubeTextureArray descriptorSet not implemented yet!");
				}
				else if (descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
					InitBufferBinding(frameIndex, binding, static_cast<Buffer*>(DefaultGpuResources::Get().GetDefaultStorageBuffer()), descriptorType);
				else
					throw std::runtime_error("DescriptorSetBinding::DescriptorSetBinding(Shader*) shader contains currently unsupported DescriptorType:" + emberVulkanUtility::ToString(descriptorType) + "!");
			}
		}
		InitStagingMaps();
		InitDescriptorSets();

		// Set default values for optional material bindings:
		if (HasBinding("normalMap"))
			SetTexture("normalMap", static_cast<Texture*>(DefaultGpuResources::Get().GetDefaultNormalMap()));
		if (HasBinding("SurfaceProperties"))
		{
			SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
			SetValue("SurfaceProperties", "surface_scaleOffset", Float4(1, 1, 0, 0));
			SetValue("SurfaceProperties", "surface_isLit", true);
			SetValue("SurfaceProperties", "surface_roughness", 0.5f);
			SetValue("SurfaceProperties", "surface_metallicity", 0);
			SetValue("SurfaceProperties", "surface_ambientOcclusion", 1.0f);
		}
		InitDefaultState();
	}
	DescriptorSetBinding::DescriptorSetBinding(const DescriptorSetBinding& source, const std::string& debugName)
		: DescriptorSetBinding(source.GetShader(), source.m_setIndex, debugName)
	{
		for (auto& [binding, uniformBufferBinding] : m_uniformBufferMap)
			uniformBufferBinding.uniformBuffer.m_hostData = source.m_uniformBufferMap.at(binding).uniformBuffer.m_hostData;
		for (const auto& [binding, textureBinding] : source.m_textureStagingMap)
			if (Texture* pTexture = textureBinding.textureHandle.TryGet())
				StageTexture(m_bindingNames.at(binding), pTexture, textureBinding.descriptorLayout);
		for (const auto& [binding, bufferHandle] : source.m_bufferStagingMap)
			if (Buffer* pBuffer = bufferHandle.TryGet())
				SetBuffer(m_bindingNames.at(binding), pBuffer);
	}
	DescriptorSetBinding::~DescriptorSetBinding()
	{
		// Queue the destruction of each descriptor set for later collection:
		for (const DescriptorSetAllocation& allocation : m_descriptorSetAllocations)
		{
			GarbageCollector::RecordFrameGarbage([allocation]()
			{
				DescriptorPoolManager::FreeDescriptorSet(allocation);
			});
		}
	}


	
	// Copy:
	std::unique_ptr<emberBackendInterface::IDescriptorSetBinding> DescriptorSetBinding::GetCopy() const
	{
		return std::make_unique<DescriptorSetBinding>(*this, m_debugName);
	}



	// Setters:
	void DescriptorSetBinding::SetTexture(const std::string& name, emberBackendInterface::ITexture* pTexture)
	{
		if (pTexture == nullptr)
		{
			LOG_WARN("DescriptorSetBinding::SetTexture(...) failed. pTexture is nullptr.");
			return;
		}
		StageTexture(name, pTexture, std::nullopt);
	}
	void DescriptorSetBinding::SetTexture(const std::string& name, emberBackendInterface::ITexture* pTexture, VkImageLayout descriptorLayout)
	{
		if (pTexture == nullptr)
		{
			LOG_WARN("DescriptorSetBinding::SetTexture(...) failed. pTexture is nullptr.");
			return;
		}
		if (descriptorLayout == VK_IMAGE_LAYOUT_UNDEFINED)
		{
			LOG_WARN("DescriptorSetBinding::SetTexture(...) failed. Descriptor layout must not be UNDEFINED.");
			return;
		}
		StageTexture(name, pTexture, descriptorLayout);
	}
	void DescriptorSetBinding::SetBuffer(const std::string& name, emberBackendInterface::IBuffer* pBuffer)
	{
		if (pBuffer == nullptr)
		{
			LOG_WARN("DescriptorSetBinding::SetBuffer(...) failed. pBuffer is nullptr.");
			return;
		}

		// If buffer with 'name' doesn't exist, skip:
		const uint32_t* pBinding = FindBindingIndex(name);
		if (!pBinding)
			return;
		auto it = m_bufferStagingMap.find(*pBinding);
		if (it == m_bufferStagingMap.end())
			return;

		// Stage buffer handle:
		it->second = BufferHandle(*static_cast<Buffer*>(pBuffer));
		for (std::unordered_set<uint32_t>& dirtyBufferBindings : m_dirtyBufferBindings)
			dirtyBufferBindings.insert(*pBinding);
	}



	// Resource replacement:
	// Each bound resource that is a key of the map is replaced by its value. A nullptr value restores the default binding.
	void DescriptorSetBinding::ReplaceTextures(const std::unordered_map<emberBackendInterface::ITexture*, emberBackendInterface::ITexture*>& replacements)
	{
		for (const auto& [binding, textureBinding] : m_textureStagingMap)
		{
			auto it = replacements.find(textureBinding.textureHandle.TryGet());
			if (it == replacements.end())
				continue;
			if (it->second != nullptr)
				StageTexture(m_bindingNames.at(binding), it->second, textureBinding.descriptorLayout);
			else
				StageDefaultTexture(binding);
		}
	}
	void DescriptorSetBinding::ReplaceBuffers(const std::unordered_map<emberBackendInterface::IBuffer*, emberBackendInterface::IBuffer*>& replacements)
	{
		for (const auto& [binding, bufferHandle] : m_bufferStagingMap)
		{
			auto it = replacements.find(bufferHandle.TryGet());
			if (it == replacements.end())
				continue;
			if (it->second != nullptr)
				SetBuffer(m_bindingNames.at(binding), it->second);
			else
				StageDefaultBuffer(binding);
		}
	}



	// Uniform Buffer Setters:
	// Simple members:
	void DescriptorSetBinding::SetInt(const std::string& bufferName, const std::string& memberName, int value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetBool(const std::string& bufferName, const std::string& memberName, bool value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetFloat(const std::string& bufferName, const std::string& memberName, float value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetFloat2(const std::string& bufferName, const std::string& memberName, const Float2& value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetFloat3(const std::string& bufferName, const std::string& memberName, const Float3& value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetFloat4(const std::string& bufferName, const std::string& memberName, const Float4& value)
	{
		SetValue(bufferName, memberName, value);
	}
	void DescriptorSetBinding::SetFloat4x4(const std::string& bufferName, const std::string& memberName, const Float4x4& value)
	{
		SetValue(bufferName, memberName, value);
	}
	// Array members:
	void DescriptorSetBinding::SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, int value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, bool value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, float value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float2& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float3& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4x4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, value);
	}
	// Array of structs members:
	void DescriptorSetBinding::SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, int value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, bool value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, float value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float2& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float3& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void DescriptorSetBinding::SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4x4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, memberName, value);
	}
	// Array of arrays members:
	void DescriptorSetBinding::SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, int value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, bool value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, float value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float2& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float3& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void DescriptorSetBinding::SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4x4& value)
	{
		SetValue(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}



	// Uniform Buffer Getters:
	// Simple members:
	int DescriptorSetBinding::GetInt(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<int>(bufferName, memberName);
	}
	bool DescriptorSetBinding::GetBool(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<bool>(bufferName, memberName);
	}
	float DescriptorSetBinding::GetFloat(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<float>(bufferName, memberName);
	}
	Float2 DescriptorSetBinding::GetFloat2(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<Float2>(bufferName, memberName);
	}
	Float3 DescriptorSetBinding::GetFloat3(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<Float3>(bufferName, memberName);
	}
	Float4 DescriptorSetBinding::GetFloat4(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<Float4>(bufferName, memberName);
	}
	Float4x4 DescriptorSetBinding::GetFloat4x4(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValue<Float4x4>(bufferName, memberName);
	}
	// Array members:
	int DescriptorSetBinding::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<int>(bufferName, arrayName, arrayIndex);
	}
	bool DescriptorSetBinding::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<bool>(bufferName, arrayName, arrayIndex);
	}
	float DescriptorSetBinding::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<float>(bufferName, arrayName, arrayIndex);
	}
	Float2 DescriptorSetBinding::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<Float2>(bufferName, arrayName, arrayIndex);
	}
	Float3 DescriptorSetBinding::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<Float3>(bufferName, arrayName, arrayIndex);
	}
	Float4 DescriptorSetBinding::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<Float4>(bufferName, arrayName, arrayIndex);
	}
	Float4x4 DescriptorSetBinding::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValue<Float4x4>(bufferName, arrayName, arrayIndex);
	}
	// Array of structs members:
	int DescriptorSetBinding::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<int>(bufferName, arrayName, arrayIndex, memberName);
	}
	bool DescriptorSetBinding::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<bool>(bufferName, arrayName, arrayIndex, memberName);
	}
	float DescriptorSetBinding::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<float>(bufferName, arrayName, arrayIndex, memberName);
	}
	Float2 DescriptorSetBinding::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<Float2>(bufferName, arrayName, arrayIndex, memberName);
	}
	Float3 DescriptorSetBinding::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<Float3>(bufferName, arrayName, arrayIndex, memberName);
	}
	Float4 DescriptorSetBinding::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<Float4>(bufferName, arrayName, arrayIndex, memberName);
	}
	Float4x4 DescriptorSetBinding::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValue<Float4x4>(bufferName, arrayName, arrayIndex, memberName);
	}
	// Array of arrays members:
	int DescriptorSetBinding::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<int>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	bool DescriptorSetBinding::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<bool>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	float DescriptorSetBinding::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<float>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float2 DescriptorSetBinding::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<Float2>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float3 DescriptorSetBinding::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<Float3>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float4 DescriptorSetBinding::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<Float4>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float4x4 DescriptorSetBinding::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValue<Float4x4>(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}



	// Getters:
	Shader* DescriptorSetBinding::GetShader() const
	{
		return m_shaderHandle.Get();
	}
	const ShaderHandle& DescriptorSetBinding::GetShaderHandle() const
	{
		return m_shaderHandle;
	}
	uint32_t DescriptorSetBinding::GetSetIndex() const
	{
		return m_setIndex;
	}
	uint64_t DescriptorSetBinding::GetGeneration() const
	{
		return m_generation;
	}
	bool DescriptorSetBinding::HasBinding(const std::string& name) const
	{
		return m_bindingIndices.contains(name);
	}
	const std::string& DescriptorSetBinding::GetDebugName() const
	{
		return m_debugName;
	}
	Texture* DescriptorSetBinding::GetTexture(const std::string& name) const
	{
        // Texture not found, return null:
		const uint32_t* pBinding = FindBindingIndex(name);
		if (!pBinding)
			return nullptr;
		auto it = m_textureMaps[Context::GetFrameIndex()].find(*pBinding);
		if (it != m_textureMaps[Context::GetFrameIndex()].end())
		{
			if (Texture* pTexture = it->second.textureHandle.TryGet())
				return pTexture;
			return m_defaultTextureStagingMap.at(*pBinding).textureHandle.Get();
		}
		return nullptr;
	}



	// Backend functionality:
	void DescriptorSetBinding::ResetToDefaults()
	{
		for (auto& [binding, uniformBufferBinding] : m_uniformBufferMap)
			uniformBufferBinding.uniformBuffer.m_hostData = m_defaultUniformBufferData.at(binding);
		for (const auto& [binding, textureBinding] : m_defaultTextureStagingMap)
			StageTexture(m_bindingNames.at(binding), textureBinding.textureHandle.Get(), textureBinding.descriptorLayout);
		for (const auto& [binding, bufferHandle] : m_defaultBufferStagingMap)
			SetBuffer(m_bindingNames.at(binding), bufferHandle.Get());
	}
	void DescriptorSetBinding::InvalidateBorrowedHandles()
	{
		m_generation++;
	}
	void DescriptorSetBinding::UpdateShaderData(uint32_t frameIndex)
	{
		// Stream uniform buffer data from host memory to GPU only for current frameIndex:
		for (auto& [binding, uniformBufferBinding] : m_uniformBufferMap)
			uniformBufferBinding.uniformBuffer.UpdateBuffer(frameIndex);

		// Change the resource the descriptor set points at to the new texture:
		for (auto& [binding, textureBinding] : m_textureMaps[frameIndex])
		{
			ResolveTextureBinding(binding);
			const TextureBinding& stagedTextureBinding = m_textureStagingMap.at(binding);
			if (textureBinding.textureHandle != stagedTextureBinding.textureHandle || textureBinding.descriptorLayout != stagedTextureBinding.descriptorLayout || m_dirtyTextureBindings[frameIndex].contains(binding))
			{
				textureBinding.textureHandle = stagedTextureBinding.textureHandle;
				textureBinding.descriptorLayout = stagedTextureBinding.descriptorLayout;
				UpdateDescriptorSet(frameIndex, textureBinding);
				m_dirtyTextureBindings[frameIndex].erase(binding);
			}
		}

		// Change the resource the descriptor set points at to the new buffer:
		for (auto& [binding, bufferBinding] : m_bufferMaps[frameIndex])
		{
			ResolveBufferBinding(binding);
			const BufferHandle& stagedBufferHandle = m_bufferStagingMap.at(binding);
			if (bufferBinding.bufferHandle != stagedBufferHandle || m_dirtyBufferBindings[frameIndex].contains(binding))
			{
				bufferBinding.bufferHandle = stagedBufferHandle;
				UpdateDescriptorSet(frameIndex, bufferBinding);
				m_dirtyBufferBindings[frameIndex].erase(binding);
			}
		}
	}
	const VkDescriptorSet& DescriptorSetBinding::GetVkDescriptorSet(uint32_t frameIndex) const
	{
		return m_descriptorSets[frameIndex];
	}
	const std::vector<VkDescriptorSet>& DescriptorSetBinding::GetVkDescriptorSets() const
	{
		return m_descriptorSets;
	}



	// Debugging:
	void DescriptorSetBinding::Print() const
	{
		LOG_INFO("DescriptorSetBinding: {}, {}", m_debugName, fmt::ptr(this));
		LOG_INFO("DescriptorSets: {}, {}", fmt::ptr(m_descriptorSets[0]), fmt::ptr(m_descriptorSets[1]));
	}
	void DescriptorSetBinding::PrintMaps() const
	{
		for (uint32_t frameIndex = 0; frameIndex < Context::GetFramesInFlight(); frameIndex++)
		{
			 LOG_INFO("UniformBufferMaps[{}]:", frameIndex);
			 for (const auto& [binding, uniformBufferBinding] : m_uniformBufferMap)
			 	LOG_TRACE("binding: {}, bindingName: {}", uniformBufferBinding.binding, m_bindingNames.at(binding));

			 LOG_INFO("TextureMaps[{}]:", frameIndex);
			 for (const auto& [binding, textureBinding] : m_textureMaps[frameIndex])
			 	LOG_TRACE("binding: {}, bindingName: {}", textureBinding.binding, m_bindingNames.at(binding));
			 
			 LOG_INFO("BufferMaps[{}]:", frameIndex);
			 for (const auto& [binding, bufferBinding] : m_bufferMaps[frameIndex])
			 {
				Buffer* pBuffer = bufferBinding.bufferHandle.TryGet();
				LOG_TRACE("binding: {}, bindingName: {}, bufferSize: {}", bufferBinding.binding, m_bindingNames.at(binding), pBuffer ? pBuffer->GetSize() : 0);
			 }
			
			LOG_TRACE("\n");
		}
	}



	// Private methods:
	const uint32_t* DescriptorSetBinding::FindBindingIndex(const std::string& name) const
	{
		auto it = m_bindingIndices.find(name);
		if (it != m_bindingIndices.end())
			return &it->second;
		LOG_WARN("Shader '{}' does not have a binding named {}", m_debugName, name);
		return nullptr;
	}
	void DescriptorSetBinding::StageTexture(const std::string& name, emberBackendInterface::ITexture* pTexture, std::optional<VkImageLayout> descriptorLayout)
	{
		// If texture with 'name' doesn't exist, skip:
		const uint32_t* pBinding = FindBindingIndex(name);
		if (!pBinding)
			return;
		auto it = m_textureStagingMap.find(*pBinding);
		if (it == m_textureStagingMap.end())
			return;

		// Stage texture with the layout expected at shader execution:
		it->second.textureHandle = TextureHandle(*static_cast<Texture*>(pTexture));
		it->second.descriptorLayout = descriptorLayout;
		for (std::unordered_set<uint32_t>& dirtyTextureBindings : m_dirtyTextureBindings)
			dirtyTextureBindings.insert(*pBinding);
	}


    
	// Initializers:
	void DescriptorSetBinding::InitUniformBufferBinding(uint32_t binding, const emberBufferLayout::BufferLayout& bufferLayout)
	{
		if (m_uniformBufferMap.contains(binding))
			return; // already initialized.

		UniformBuffer uniformBuffer(bufferLayout);
		uniformBuffer.SetDebugName("UniformBuffer_Binding" + m_bindingNames.at(binding) + "_" + m_debugName);
		m_uniformBufferMap.emplace(binding, UniformBufferBinding{binding, std::move(uniformBuffer)});
	}
	void DescriptorSetBinding::InitTextureBinding(uint32_t frameIndex, uint32_t binding, Texture* pTexture, VkDescriptorType descriptorType)
	{
		auto it = m_textureMaps[frameIndex].find(binding);
		if (it == m_textureMaps[frameIndex].end())
		{
			TextureHandle textureHandle(*pTexture);
			m_textureMaps[frameIndex].emplace(binding, TextureBinding{binding, textureHandle, descriptorType});
		}
	}
	void DescriptorSetBinding::InitBufferBinding(uint32_t frameIndex, uint32_t binding, Buffer* pBuffer, VkDescriptorType descriptorType)
	{
		auto it = m_bufferMaps[frameIndex].find(binding);
		if (it == m_bufferMaps[frameIndex].end())
		{
			BufferHandle bufferHandle(*pBuffer);
			m_bufferMaps[frameIndex].emplace(binding, BufferBinding{binding, bufferHandle, descriptorType});
		}
	}
	void DescriptorSetBinding::InitStagingMaps()
	{
		for (auto& [binding, textureBinding] : m_textureMaps[0])
			m_textureStagingMap.emplace(binding, textureBinding);
		for (auto& [binding, bufferBinding] : m_bufferMaps[0])
			m_bufferStagingMap.emplace(binding, bufferBinding.bufferHandle);
	}
	void DescriptorSetBinding::InitDescriptorSets()
	{
		CreateDescriptorSets();
		for (uint32_t frameIndex = 0; frameIndex < Context::GetFramesInFlight(); frameIndex++)
		{
			for (auto& [_, uniformBufferBinding] : m_uniformBufferMap)
				UpdateDescriptorSet(frameIndex, uniformBufferBinding);
			for (auto& [_, textureBinding] : m_textureMaps[frameIndex])
				UpdateDescriptorSet(frameIndex, textureBinding);
			for (auto& [_, bufferBinding] : m_bufferMaps[frameIndex])
				UpdateDescriptorSet(frameIndex, bufferBinding);
		}
	}
	void DescriptorSetBinding::InitDefaultState()
	{
		for (const auto& [binding, uniformBufferBinding] : m_uniformBufferMap)
			m_defaultUniformBufferData.emplace(binding, uniformBufferBinding.uniformBuffer.m_hostData);
		m_defaultTextureStagingMap = m_textureStagingMap;
		m_defaultBufferStagingMap = m_bufferStagingMap;
	}
	Texture* DescriptorSetBinding::ResolveTextureBinding(uint32_t binding)
	{
		TextureBinding& textureBinding = m_textureStagingMap.at(binding);
		if (Texture* pTexture = textureBinding.textureHandle.TryGet())
			return pTexture;
		return StageDefaultTexture(binding);
	}
	Buffer* DescriptorSetBinding::ResolveBufferBinding(uint32_t binding)
	{
		BufferHandle& bufferHandle = m_bufferStagingMap.at(binding);
		if (Buffer* pBuffer = bufferHandle.TryGet())
			return pBuffer;
		return StageDefaultBuffer(binding);
	}
	Texture* DescriptorSetBinding::StageDefaultTexture(uint32_t binding)
	{
		const TextureBinding& defaultTextureBinding = m_defaultTextureStagingMap.at(binding);
		Texture* pDefaultTexture = defaultTextureBinding.textureHandle.Get();
		StageTexture(m_bindingNames.at(binding), pDefaultTexture, defaultTextureBinding.descriptorLayout);
		return pDefaultTexture;
	}
	Buffer* DescriptorSetBinding::StageDefaultBuffer(uint32_t binding)
	{
		Buffer* pDefaultBuffer = m_defaultBufferStagingMap.at(binding).Get();
		SetBuffer(m_bindingNames.at(binding), pDefaultBuffer);
		return pDefaultBuffer;
	}



	// Descriptor Set management:
	void DescriptorSetBinding::CreateDescriptorSets()
	{
		m_descriptorSets.resize(Context::GetFramesInFlight());
		m_descriptorSetAllocations.reserve(Context::GetFramesInFlight());
		for (uint32_t frameIndex = 0; frameIndex < Context::GetFramesInFlight(); frameIndex++)
		{
			DescriptorSetAllocation allocation = DescriptorPoolManager::AllocateDescriptorSet(GetShader()->GetVkDescriptorSetLayout()[m_setIndex], "DescriptorSet" + std::to_string(m_setIndex) + "_Frame" + std::to_string(frameIndex) + "_" + m_debugName);
			m_descriptorSetAllocations.push_back(allocation);
			m_descriptorSets[frameIndex] = allocation.descriptorSet;
		}
	}
	void DescriptorSetBinding::UpdateDescriptorSet(uint32_t frameIndex, const UniformBufferBinding& uniformBufferBinding)
	{
		VkDescriptorBufferInfo bufferInfo = {};
		bufferInfo.buffer = uniformBufferBinding.uniformBuffer.GetVmaBuffer()->GetVkBuffer();
		bufferInfo.offset = uniformBufferBinding.uniformBuffer.GetBufferOffset(frameIndex);
		bufferInfo.range = uniformBufferBinding.uniformBuffer.GetSize();

		VkWriteDescriptorSet descriptorWrite = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		descriptorWrite.dstSet = m_descriptorSets[frameIndex];
		descriptorWrite.dstBinding = uniformBufferBinding.binding;
		descriptorWrite.dstArrayElement = 0;
		descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		descriptorWrite.descriptorCount = 1;
		descriptorWrite.pBufferInfo = &bufferInfo;
		descriptorWrite.pImageInfo = nullptr;
		descriptorWrite.pTexelBufferView = nullptr;

		vkUpdateDescriptorSets(Context::GetVkDevice(), 1, &descriptorWrite, 0, nullptr);
	}
	void DescriptorSetBinding::UpdateDescriptorSet(uint32_t frameIndex, const TextureBinding& textureBinding)
	{
		Texture* pTexture = textureBinding.textureHandle.Get();
		VkDescriptorImageInfo imageInfo = {};
		if (textureBinding.descriptorLayout)
			imageInfo.imageLayout = *textureBinding.descriptorLayout;
		else if (textureBinding.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
			imageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
		else
			imageInfo.imageLayout = pTexture->GetVmaImage(frameIndex)->GetImageLayout();
		imageInfo.imageView = pTexture->GetVmaImage(frameIndex)->GetVkImageView();

		VkWriteDescriptorSet descriptorWrite = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		descriptorWrite.dstSet = m_descriptorSets[frameIndex];
		descriptorWrite.dstBinding = textureBinding.binding;
		descriptorWrite.dstArrayElement = 0;
		descriptorWrite.descriptorType = textureBinding.descriptorType;
		descriptorWrite.descriptorCount = 1;
		descriptorWrite.pBufferInfo = nullptr;
		descriptorWrite.pImageInfo = &imageInfo;
		descriptorWrite.pTexelBufferView = nullptr;

		vkUpdateDescriptorSets(Context::GetVkDevice(), 1, &descriptorWrite, 0, nullptr);
	}
	void DescriptorSetBinding::UpdateDescriptorSet(uint32_t frameIndex, const BufferBinding& bufferBinding)
	{
		Buffer* pBuffer = bufferBinding.bufferHandle.Get();
		VkDescriptorBufferInfo bufferInfo = {};
		bufferInfo.buffer = pBuffer->GetVmaBuffer()->GetVkBuffer();
		bufferInfo.offset = 0;
		bufferInfo.range = pBuffer->GetSize();

		VkWriteDescriptorSet descriptorWrite = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
		descriptorWrite.dstSet = m_descriptorSets[frameIndex];
		descriptorWrite.dstBinding = bufferBinding.binding;
		descriptorWrite.dstArrayElement = 0;
		descriptorWrite.descriptorType = bufferBinding.descriptorType;
		descriptorWrite.descriptorCount = 1;
		descriptorWrite.pBufferInfo = &bufferInfo;
		descriptorWrite.pImageInfo = nullptr;
		descriptorWrite.pTexelBufferView = nullptr;

		vkUpdateDescriptorSets(Context::GetVkDevice(), 1, &descriptorWrite, 0, nullptr);
	}



	// Getter templates, used in actual getters:
	template<typename T>
	T DescriptorSetBinding::GetValue(const std::string& bufferName, const std::string& memberName) const
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return T();

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			return it->second.uniformBuffer.GetValue<T>(memberName);
		return T();
	}
	template<typename T>
	T DescriptorSetBinding::GetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return T();

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			return it->second.uniformBuffer.GetValue<T>(arrayName, arrayIndex);
		return T();
	}
	template<typename T>
	T DescriptorSetBinding::GetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return T();

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			return it->second.uniformBuffer.GetValue<T>(arrayName, arrayIndex, memberName);
		return T();
	}
	template<typename T>
	T DescriptorSetBinding::GetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return T();

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			return it->second.uniformBuffer.GetValue<T>(arrayName, arrayIndex, subArrayName, subArrayIndex);
		return T();
	}



	// Setter templates, used in actual setters:
	template<typename T>
	void DescriptorSetBinding::SetValue(const std::string& bufferName, const std::string& memberName, const T& value)
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return;

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			it->second.uniformBuffer.SetValue(memberName, value);
	}
	template<typename T>
	void DescriptorSetBinding::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const T& value)
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return;

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			it->second.uniformBuffer.SetValue(arrayName, arrayIndex, value);
	}
	template<typename T>
	void DescriptorSetBinding::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const T& value)
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return;

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			it->second.uniformBuffer.SetValue(arrayName, arrayIndex, memberName, value);
	}
	template<typename T>
	void DescriptorSetBinding::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const T& value)
	{
		const uint32_t* pBinding = FindBindingIndex(bufferName);
		if (!pBinding)
			return;

		auto it = m_uniformBufferMap.find(*pBinding);
		if (it != m_uniformBufferMap.end())
			it->second.uniformBuffer.SetValue(arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
}