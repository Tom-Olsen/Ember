#pragma once
#include "iTexture.h"
#include "iVulkanTexture.h"
#include "commonTextureFormat.h"
#include "commonTextureImageCountMode.h"
#include "vulkanGpuResourceHandle.h"
#include "vulkanRendererExport.h"
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
#include <vulkan/vulkan.h>



// Forward declarations:
typedef struct VkImageView_T* VkImageView;



namespace vulkanRendererBackend
{
	// Forward declarations:
	class StagingBuffer;
	class TextureHandle;
	class VmaBuffer;
	class VmaImage;
	struct DeviceQueue;
	template<typename T>
	class GpuResourceRegistry;



	/// <summary>
	/// Base class for different kinds of textures: 1d, 2d, 3d, cube.
	/// </summary>
	class VULKAN_RENDERER_API Texture : public emberBackendInterface::ITexture, public emberBackendInterface::IVulkanTexture
	{
		// Friends:
		friend class TextureHandle;

	private: // Static members:
		static GpuResourceRegistry<Texture> s_resourceRegistry;

	protected: // Static members:
		static std::unordered_set<VkFormat> s_valid08BitFormats;
		static std::unordered_set<VkFormat> s_valid16BitFormats;
		static std::unordered_set<VkFormat> s_valid32BitFormats;
		static std::unordered_set<VkFormat> s_valid64BitFormats;
		static std::unordered_set<VkFormat> s_validPacked32BitFormats;
		static std::unordered_set<VkFormat> s_validSingleChannelFormats;
		static std::unordered_set<VkFormat> s_validDoubleChannelFormats;
		static std::unordered_set<VkFormat> s_validTripleChannelFormats;
		static std::unordered_set<VkFormat> s_validQuadrupleChannelFormats;
		static std::unordered_set<VkFormat> s_validDepthFormats;
		static std::unordered_set<VkFormat> s_validStencilFormats;

	protected: // Members:
		uint32_t m_width;
		uint32_t m_height;
		uint32_t m_depth;
		uint32_t m_channels;
		VkFormat m_format;
		VkDescriptorType m_vkDescriptorType;
		emberCommon::TextureImageCountMode m_imageCountMode;
		std::vector<std::unique_ptr<VmaImage>> m_pImages;
		GpuResourceHandle m_registrationHandle;

	protected: // Methods:
		// Constructor:
		Texture(emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);

	public: // Methods:
		// Destructor:
		virtual ~Texture();

		// Non-copyable:
		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		// Movable:
		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;

		// Getters:
		uint32_t GetWidth() const override;
		uint32_t GetHeight() const override;
		uint32_t GetDepth() const override;
		uint32_t GetChannels() const override;
		const emberCommon::TextureFormat GetTextureFormat() const override;
		emberCommon::TextureImageCountMode GetImageCountMode() const override;
		VkFormat GetFormat() const;
		VmaImage* const GetVmaImage() const;
		VmaImage* const GetVmaImage(uint32_t frameIndex) const;
		VkDescriptorType GetVkDescriptorType() const;
		const VkImageView& GetVkImageView() const;
		VkImageView GetVkImageView(uint32_t frameIndex) const override;
		VkImageLayout GetVkImageLayout(uint32_t frameIndex) const override;

		// Data transfer:
		void CopyTo(emberBackendInterface::ITexture& destination) const override;

        // Debugging:
        void SetDebugName(const std::string& name) override;

	protected: // Methods:
		uint32_t GetChannelCount(VkFormat format);
		uint32_t BytesPerTexel(VkFormat format);
		bool IsValidImageFormat(VkFormat format);
		bool IsDepthFormat(VkFormat format);
		bool IsStencilFormat(VkFormat format);
		uint64_t GetImageSize(const VkImageSubresourceRange& subresourceRange, VkFormat format);
		void CreateImageBase(VkImageType imageType, VkImageSubresourceRange& subresourceRange, VkFormat format, VkImageUsageFlags usageFlags, VkImageCreateFlags imageFlags, VkMemoryPropertyFlags memoryFlags, VkImageViewType viewType, const DeviceQueue& queue);
		// Gpu commands:
        StagingBuffer* StageData(void* data);
		void PrepareForStorage();
		void ClearAndPrepareForSampling();
		void UploadAndPrepareForSampling(StagingBuffer* pStagingBuffer);
		void UploadAndPrepareForStorage(StagingBuffer* pStagingBuffer);
		void RecordUploadAndPrepareForSamplingCommands(VkCommandBuffer transferCommandBuffer, VkCommandBuffer graphicsCommandBuffer, StagingBuffer* pStagingBuffer, VmaImage* pImage);

	private: // Methods:
		void UnregisterResource();
		void RebindResource();
	};
}