#include "vulkanTexture.h"
#include "logger.h"
#include "vmaImage.h"
#include "vulkanAccessMask.h"
#include "vulkanContext.h"
#include "vulkanConvertTextureFormat.h"
#include "vulkanDeviceQueue.h"
#include "vulkanFormatToString.h"
#include "vulkanGpuResourceRegistry.h"
#include "vulkanLogicalDevice.h"
#include "vulkanMacros.h"
#include "vulkanPhysicalDevice.h"
#include "vulkanSingleTimeCommand.h"
#include "vulkanStagingBuffer.h"
#include <algorithm>
#include <assert.h>
#include <stdexcept>
#include <utility>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Static members:
	GpuResourceRegistry<Texture> Texture::s_resourceRegistry;
	std::unordered_set<VkFormat> Texture::s_valid08BitFormats =
	{
		VK_FORMAT_R8_SRGB, VK_FORMAT_R8_UINT, VK_FORMAT_R8_SINT, VK_FORMAT_R8_USCALED, VK_FORMAT_R8_SSCALED, VK_FORMAT_R8_UNORM, VK_FORMAT_R8_SNORM,
		VK_FORMAT_R8G8_SRGB, VK_FORMAT_R8G8_UINT, VK_FORMAT_R8G8_SINT, VK_FORMAT_R8G8_USCALED, VK_FORMAT_R8G8_SSCALED, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8_SNORM,
		VK_FORMAT_R8G8B8_SRGB, VK_FORMAT_R8G8B8_UINT, VK_FORMAT_R8G8B8_SINT, VK_FORMAT_R8G8B8_USCALED, VK_FORMAT_R8G8B8_SSCALED, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8_SNORM,
		VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8A8_UINT, VK_FORMAT_R8G8B8A8_SINT, VK_FORMAT_R8G8B8A8_USCALED, VK_FORMAT_R8G8B8A8_SSCALED, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SNORM,
	};
	std::unordered_set<VkFormat> Texture::s_valid16BitFormats =
	{
		VK_FORMAT_R16_UINT, VK_FORMAT_R16_SINT, VK_FORMAT_R16_USCALED, VK_FORMAT_R16_SSCALED, VK_FORMAT_R16_UNORM, VK_FORMAT_R16_SNORM, VK_FORMAT_R16_SFLOAT,
		VK_FORMAT_R16G16_UINT, VK_FORMAT_R16G16_SINT, VK_FORMAT_R16G16_USCALED, VK_FORMAT_R16G16_SSCALED, VK_FORMAT_R16G16_UNORM, VK_FORMAT_R16G16_SNORM, VK_FORMAT_R16G16_SFLOAT,
		VK_FORMAT_R16G16B16_UINT, VK_FORMAT_R16G16B16_SINT, VK_FORMAT_R16G16B16_USCALED, VK_FORMAT_R16G16B16_SSCALED, VK_FORMAT_R16G16B16_UNORM, VK_FORMAT_R16G16B16_SNORM, VK_FORMAT_R16G16B16_SFLOAT,
		VK_FORMAT_R16G16B16A16_UINT, VK_FORMAT_R16G16B16A16_SINT, VK_FORMAT_R16G16B16A16_USCALED, VK_FORMAT_R16G16B16A16_SSCALED, VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R16G16B16A16_SNORM, VK_FORMAT_R16G16B16A16_SFLOAT,
	};
	std::unordered_set<VkFormat> Texture::s_valid32BitFormats =
	{
		VK_FORMAT_R32_UINT, VK_FORMAT_R32_SINT, VK_FORMAT_R32_SFLOAT,
		VK_FORMAT_R32G32_UINT, VK_FORMAT_R32G32_SINT, VK_FORMAT_R32G32_SFLOAT,
		VK_FORMAT_R32G32B32_UINT, VK_FORMAT_R32G32B32_SINT, VK_FORMAT_R32G32B32_SFLOAT,
		VK_FORMAT_R32G32B32A32_UINT, VK_FORMAT_R32G32B32A32_SINT, VK_FORMAT_R32G32B32A32_SFLOAT,
	};
	std::unordered_set<VkFormat> Texture::s_valid64BitFormats =
	{
		VK_FORMAT_R64_UINT, VK_FORMAT_R64_SINT, VK_FORMAT_R64_SFLOAT,
		VK_FORMAT_R64G64_UINT, VK_FORMAT_R64G64_SINT, VK_FORMAT_R64G64_SFLOAT,
		VK_FORMAT_R64G64B64_UINT, VK_FORMAT_R64G64B64_SINT, VK_FORMAT_R64G64B64_SFLOAT,
		VK_FORMAT_R64G64B64A64_UINT, VK_FORMAT_R64G64B64A64_SINT, VK_FORMAT_R64G64B64A64_SFLOAT
	};
	std::unordered_set<VkFormat> Texture::s_validPacked32BitFormats =
	{
		VK_FORMAT_A2B10G10R10_UNORM_PACK32
	};
	std::unordered_set<VkFormat> Texture::s_validSingleChannelFormats =
	{
		VK_FORMAT_R8_SRGB, VK_FORMAT_R8_UINT, VK_FORMAT_R8_SINT, VK_FORMAT_R8_USCALED, VK_FORMAT_R8_SSCALED, VK_FORMAT_R8_UNORM, VK_FORMAT_R8_SNORM,
		VK_FORMAT_R16_UINT, VK_FORMAT_R16_SINT, VK_FORMAT_R16_USCALED, VK_FORMAT_R16_SSCALED, VK_FORMAT_R16_UNORM, VK_FORMAT_R16_SNORM, VK_FORMAT_R16_SFLOAT,
		VK_FORMAT_R32_UINT, VK_FORMAT_R32_SINT, VK_FORMAT_R32_SFLOAT,
		VK_FORMAT_R64_UINT, VK_FORMAT_R64_SINT, VK_FORMAT_R64_SFLOAT,
	};
	std::unordered_set<VkFormat> Texture::s_validDoubleChannelFormats =
	{
		VK_FORMAT_R8G8_SRGB, VK_FORMAT_R8G8_UINT, VK_FORMAT_R8G8_SINT, VK_FORMAT_R8G8_USCALED, VK_FORMAT_R8G8_SSCALED, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8_SNORM,
		VK_FORMAT_R16G16_UINT, VK_FORMAT_R16G16_SINT, VK_FORMAT_R16G16_USCALED, VK_FORMAT_R16G16_SSCALED, VK_FORMAT_R16G16_UNORM, VK_FORMAT_R16G16_SNORM, VK_FORMAT_R16G16_SFLOAT,
		VK_FORMAT_R32G32_UINT, VK_FORMAT_R32G32_SINT, VK_FORMAT_R32G32_SFLOAT,
		VK_FORMAT_R64G64_UINT, VK_FORMAT_R64G64_SINT, VK_FORMAT_R64G64_SFLOAT,
	};
	std::unordered_set<VkFormat> Texture::s_validTripleChannelFormats =
	{
		VK_FORMAT_R8G8B8_SRGB, VK_FORMAT_R8G8B8_UINT, VK_FORMAT_R8G8B8_SINT, VK_FORMAT_R8G8B8_USCALED, VK_FORMAT_R8G8B8_SSCALED, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8_SNORM,
		VK_FORMAT_R16G16B16_UINT, VK_FORMAT_R16G16B16_SINT, VK_FORMAT_R16G16B16_USCALED, VK_FORMAT_R16G16B16_SSCALED, VK_FORMAT_R16G16B16_UNORM, VK_FORMAT_R16G16B16_SNORM, VK_FORMAT_R16G16B16_SFLOAT,
		VK_FORMAT_R32G32B32_UINT, VK_FORMAT_R32G32B32_SINT, VK_FORMAT_R32G32B32_SFLOAT,
		VK_FORMAT_R64G64B64_UINT, VK_FORMAT_R64G64B64_SINT, VK_FORMAT_R64G64B64_SFLOAT,
	};
	std::unordered_set<VkFormat> Texture::s_validQuadrupleChannelFormats =
	{
		VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8A8_UINT, VK_FORMAT_R8G8B8A8_SINT, VK_FORMAT_R8G8B8A8_USCALED, VK_FORMAT_R8G8B8A8_SSCALED, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SNORM,
		VK_FORMAT_R16G16B16A16_UINT, VK_FORMAT_R16G16B16A16_SINT, VK_FORMAT_R16G16B16A16_USCALED, VK_FORMAT_R16G16B16A16_SSCALED, VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R16G16B16A16_SNORM, VK_FORMAT_R16G16B16A16_SFLOAT,
		VK_FORMAT_R32G32B32A32_UINT, VK_FORMAT_R32G32B32A32_SINT, VK_FORMAT_R32G32B32A32_SFLOAT,
		VK_FORMAT_R64G64B64A64_UINT, VK_FORMAT_R64G64B64A64_SINT, VK_FORMAT_R64G64B64A64_SFLOAT,
		VK_FORMAT_A2B10G10R10_UNORM_PACK32
	};
	std::unordered_set<VkFormat> Texture::s_validDepthFormats =
	{ VK_FORMAT_D16_UNORM, VK_FORMAT_D16_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT };
	std::unordered_set<VkFormat> Texture::s_validStencilFormats =
	{ VK_FORMAT_S8_UINT, VK_FORMAT_D16_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT };



	// Protected methods:
	// Constructor:
	Texture::Texture(emberCommon::TextureImageCountMode imageCountMode)
		: m_imageCountMode(imageCountMode)
		, m_registrationHandle(s_resourceRegistry.Register(this))
	{

	}



	// Public methods:
	// Destructor:
	Texture::~Texture()
	{
		UnregisterResource();
	}



	// Movable:
	Texture::Texture(Texture&& other) noexcept
		: m_width(other.m_width)
		, m_height(other.m_height)
		, m_depth(other.m_depth)
		, m_channels(other.m_channels)
		, m_format(other.m_format)
		, m_vkDescriptorType(other.m_vkDescriptorType)
		, m_imageCountMode(other.m_imageCountMode)
		, m_pImages(std::move(other.m_pImages))
		, m_registrationHandle(other.m_registrationHandle)
	{
		RebindResource();
		other.m_registrationHandle = GpuResourceHandle();
	}
	Texture& Texture::operator=(Texture&& other) noexcept
	{
		if (this != &other)
		{
			UnregisterResource();
			m_width = other.m_width;
			m_height = other.m_height;
			m_depth = other.m_depth;
			m_channels = other.m_channels;
			m_format = other.m_format;
			m_vkDescriptorType = other.m_vkDescriptorType;
			m_imageCountMode = other.m_imageCountMode;
			m_pImages = std::move(other.m_pImages);
			m_registrationHandle = other.m_registrationHandle;
			RebindResource();
			other.m_registrationHandle = GpuResourceHandle();
		}
		return *this;
	}



	// Public methods:
	// Getters:
	uint32_t Texture::GetWidth() const
	{
		return m_width;
	}
	uint32_t Texture::GetHeight() const
	{
		return m_height;
	}
	uint32_t Texture::GetDepth() const
	{
		return m_depth;
	}
	uint32_t Texture::GetChannels() const
	{
		return m_channels;
	}
	const emberCommon::TextureFormat Texture::GetTextureFormat() const
	{
		return TextureFormatVulkanToCommon(m_format);
	}
	emberCommon::TextureImageCountMode Texture::GetImageCountMode() const
	{
		return m_imageCountMode;
	}
	VkFormat Texture::GetFormat() const
	{
		return m_format;
	}
	VmaImage* const Texture::GetVmaImage() const
	{
		if (m_imageCountMode != emberCommon::TextureImageCountMode::single)
			throw std::runtime_error("Texture::GetVmaImage() failed. A frame index is required for per-frame-in-flight textures.");
		return m_pImages.at(0).get();
	}
	VmaImage* const Texture::GetVmaImage(uint32_t frameIndex) const
	{
		if (m_imageCountMode == emberCommon::TextureImageCountMode::single)
			return m_pImages.at(0).get();
		if (frameIndex >= m_pImages.size())
			throw std::out_of_range("Texture frame index is out of range.");
		return m_pImages.at(frameIndex).get();
	}
	VkDescriptorType Texture::GetVkDescriptorType() const
	{
		return m_vkDescriptorType;
	}
	const VkImageView& Texture::GetVkImageView() const
	{
		return GetVmaImage()->GetVkImageView();
	}
	VkImageView Texture::GetVkImageView(uint32_t frameIndex) const
	{
		return GetVmaImage(frameIndex)->GetVkImageView();
	}
	VkImageLayout Texture::GetVkImageLayout(uint32_t frameIndex) const
	{
		return GetVmaImage(frameIndex)->GetImageLayout();
	}



	// Data transfer:
	void Texture::CopyTo(emberBackendInterface::ITexture& destination) const
	{
		// Validate destination texture:
		Texture& destinationTexture = dynamic_cast<Texture&>(destination);
		if (&destinationTexture == this || destinationTexture.m_format != m_format || destinationTexture.m_pImages.size() != m_pImages.size())
			throw std::invalid_argument("Texture::CopyTo(...) requires a separate texture with the same format and image count.");
		for (size_t imageIndex = 0; imageIndex < m_pImages.size(); imageIndex++)
		{
			const VmaImage& sourceImage = *m_pImages[imageIndex];
			const VmaImage& destinationImage = *destinationTexture.m_pImages[imageIndex];
			const VkImageSubresourceRange& sourceRange = sourceImage.GetImageSubresourceRange();
			const VkImageSubresourceRange& destinationRange = destinationImage.GetImageSubresourceRange();
			if (sourceImage.GetExtent() != destinationImage.GetExtent() || sourceRange.levelCount != destinationRange.levelCount || sourceRange.layerCount != destinationRange.layerCount)
				throw std::invalid_argument("Texture::CopyTo(...) requires a texture with the same size, mip levels and layers.");
		}

		// Begin single time command on graphics queue:
		const DeviceQueue& graphicsQueue = Context::GetLogicalDevice()->GetGraphicsQueue();
		const VkCommandBuffer commandBuffer = SingleTimeCommand::BeginCommand(graphicsQueue);

		for (size_t imageIndex = 0; imageIndex < m_pImages.size(); imageIndex++)
		{
			VmaImage* pSourceImage = m_pImages[imageIndex].get();
			VmaImage* pDestinationImage = destinationTexture.m_pImages[imageIndex].get();

			// An undefined layout means nothing was written to the image yet, e.g. a new render texture. There is no content to copy:
			VkImageLayout originalLayout = pSourceImage->GetImageLayout();
			if (originalLayout == VK_IMAGE_LAYOUT_UNDEFINED)
				continue;

			// Transition 0: Layout: original->transfer, makes earlier writes visible to the copy:
			{
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_COPY_BIT;
				AccessMask srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
				pSourceImage->TransitionLayout(commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, srcStage, dstStage, srcAccessMask, VK_ACCESS_2_TRANSFER_READ_BIT);
				pDestinationImage->TransitionLayout(commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, srcStage, dstStage, srcAccessMask, VK_ACCESS_2_TRANSFER_WRITE_BIT);
			}

			// Copy: source -> destination
			VmaImage::CopyImageToImage(commandBuffer, pSourceImage, pDestinationImage, graphicsQueue);

			// Transition 1: Layout: transfer->original, makes the copied data visible to later work.
			// The destination is used the same way as the source, so it gets the same layout:
			{
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_COPY_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
				AccessMask dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
				pSourceImage->TransitionLayout(commandBuffer, originalLayout, srcStage, dstStage, VK_ACCESS_2_NONE, dstAccessMask);
				pDestinationImage->TransitionLayout(commandBuffer, originalLayout, srcStage, dstStage, VK_ACCESS_2_TRANSFER_WRITE_BIT, dstAccessMask);
			}
		}

		// End single time command:
		SingleTimeCommand::EndCommandAndSynchronizeQueues(graphicsQueue, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
	}



    // Debugging:
    void Texture::SetDebugName(const std::string& name)
    {
		for (uint32_t imageIndex = 0; imageIndex < m_pImages.size(); imageIndex++)
		{
			const std::string suffix = m_imageCountMode == emberCommon::TextureImageCountMode::single ? "" : "_Frame" + std::to_string(imageIndex);
			NAME_VK_OBJECT(m_pImages[imageIndex]->GetVkImage(), "Image_" + name + suffix);
			NAME_VK_OBJECT(m_pImages[imageIndex]->GetVkImageView(), "ImageView_" + name + suffix);
		}
    }



	// Protected methods:
	uint32_t Texture::GetChannelCount(VkFormat format)
	{
		if (s_validSingleChannelFormats.contains(format))
			return 1;
		if (s_validDoubleChannelFormats.contains(format))
			return 2;
		if (s_validTripleChannelFormats.contains(format))
			return 3;
		if (s_validQuadrupleChannelFormats.contains(format))
			return 4;

		int channels = 0;
		if (s_validDepthFormats.contains(format))
			channels += 1;
		if (s_validStencilFormats.contains(format))
			channels += 1;
		if (channels > 0)
			return channels;

		throw std::runtime_error("Unsupported Texture format: " + emberVulkanUtility::ToString(format));
		return -1;
	}
	uint32_t Texture::BytesPerTexel(VkFormat format)
	{

        // Color formats:
		if (s_valid08BitFormats.contains(format))
			return GetChannelCount(format);
		if (s_valid16BitFormats.contains(format))
			return 2 * GetChannelCount(format);
		if (s_valid32BitFormats.contains(format))
			return 4 * GetChannelCount(format);
		if (s_valid64BitFormats.contains(format))
			return 8 * GetChannelCount(format);
            
		// Packed formats:
		if (s_validPacked32BitFormats.contains(format))
			return 4;

        // Depth/Stencil formats:
        if (format == VK_FORMAT_S8_UINT)
            return 1;
        if (format == VK_FORMAT_D16_UNORM)
            return 2;
        if (format == VK_FORMAT_D16_UNORM_S8_UINT)
            return 3;
        if (format == VK_FORMAT_D24_UNORM_S8_UINT)
            return 4;
        if (format == VK_FORMAT_D32_SFLOAT)
            return 4;
        if (format == VK_FORMAT_D32_SFLOAT_S8_UINT)
            return 8;

		throw std::runtime_error("Unsupported Texture format: " + emberVulkanUtility::ToString(format));
		return -1;
	}
	bool Texture::IsValidImageFormat(VkFormat format)
	{
		return s_valid08BitFormats.contains(format) || s_valid16BitFormats.contains(format) || s_valid32BitFormats.contains(format) || s_valid64BitFormats.contains(format) || s_validPacked32BitFormats.contains(format);
	}
	bool Texture::IsDepthFormat(VkFormat format)
	{
		return s_validDepthFormats.contains(format);
	}
	bool Texture::IsStencilFormat(VkFormat format)
	{
		return s_validStencilFormats.contains(format);
	}
	uint64_t Texture::GetImageSize(const VkImageSubresourceRange& subresourceRange, VkFormat format)
	{
		uint64_t imageSize = 0;
		uint64_t width = m_width;
		uint64_t height = m_height;
		uint64_t depth = m_depth;
		uint64_t bytesPerTexel = BytesPerTexel(format);

		for (uint32_t i = 0; i < subresourceRange.levelCount; i++)
		{
			imageSize += width * height * depth * subresourceRange.layerCount * bytesPerTexel;
			width = width > 1 ? width / 2 : 1;
			height = height > 1 ? height / 2 : 1;
			depth = depth > 1 ? depth / 2 : 1;
		}
		return imageSize;
	}
	void Texture::CreateImageBase(VkImageType imageType, VkImageSubresourceRange& subresourceRange, VkFormat format, VkImageUsageFlags usageFlags, VkImageCreateFlags imageFlags, VkMemoryPropertyFlags memoryFlags, VkImageViewType viewType, const DeviceQueue& queue)
	{
		// Clamp dimensions to hardware limits:
		uint32_t maxDimension = 0;
		switch (imageType)
		{
		case VK_IMAGE_TYPE_1D: maxDimension = Context::GetPhysicalDevice()->GetMaxImageDimension1d(); break;
		case VK_IMAGE_TYPE_2D: maxDimension = Context::GetPhysicalDevice()->GetMaxImageDimension2d(); break;
		case VK_IMAGE_TYPE_3D: maxDimension = Context::GetPhysicalDevice()->GetMaxImageDimension3d(); break;
		default: throw std::runtime_error("Texture::CreateImageBase: unknown VkImageType: " + std::to_string(static_cast<int>(imageType)));
		}
		uint32_t width = std::clamp(m_width, 1u, maxDimension);
		uint32_t height = std::clamp(m_height, 1u, maxDimension);
		uint32_t depth = std::clamp(m_depth, 1u, maxDimension);
		if (width != m_width || height != m_height || depth != m_depth)
		{
			LOG_WARN("Texture::CreateImageBase: dimensions ({}, {}, {}) exceed hardware limits [1, {}], clamped to ({}, {}, {}).", m_width, m_height, m_depth, maxDimension, width, height, depth);
			m_width = width;
			m_height = height;
			m_depth = depth;
		}

		VkImageCreateInfo imageInfo = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		imageInfo.imageType = imageType;
		imageInfo.extent = { m_width, m_height, m_depth };
		imageInfo.mipLevels = subresourceRange.levelCount;
		imageInfo.arrayLayers = subresourceRange.layerCount;
		imageInfo.format = format;
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		imageInfo.usage = usageFlags;
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.flags = imageFlags;
		imageInfo.queueFamilyIndexCount = 1;
		imageInfo.pQueueFamilyIndices = &queue.familyIndex;

		VmaAllocationCreateInfo allocInfo = {};
		allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		allocInfo.requiredFlags = memoryFlags;

		const uint32_t imageCount = m_imageCountMode == emberCommon::TextureImageCountMode::single ? 1 : Context::GetFramesInFlight();
		m_pImages.reserve(imageCount);
		for (uint32_t imageIndex = 0; imageIndex < imageCount; imageIndex++)
			m_pImages.push_back(std::make_unique<VmaImage>(imageInfo, allocInfo, GetImageSize(subresourceRange, format), subresourceRange, viewType, queue));
	}



    // Gpu commands:
	StagingBuffer* Texture::StageData(void* data)
	{
		uint64_t layerCount = m_pImages.front()->GetImageSubresourceRange().layerCount;
		uint64_t bufferSize = layerCount * m_width * m_height * m_depth * BytesPerTexel(m_format);
		StagingBuffer* pStagingBuffer = new StagingBuffer(bufferSize);
		pStagingBuffer->SetData(data, bufferSize);
		return pStagingBuffer;
	}
	void Texture::PrepareForStorage()
	{
		VkImageLayout newLayout = VK_IMAGE_LAYOUT_GENERAL;
		VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
		VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
		AccessMask srcAccessMask = AccessMasks::TopOfPipe::none;
		AccessMask dstAccessMask = AccessMasks::ComputeShader::memoryRead | AccessMasks::ComputeShader::memoryWrite;
		for (const std::unique_ptr<VmaImage>& pImage : m_pImages)
			pImage->TransitionLayout(newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
	}
	void Texture::ClearAndPrepareForSampling()
	{
		const DeviceQueue& transferQueue = Context::GetLogicalDevice()->GetTransferQueue();
		VkCommandBuffer commandBuffer = SingleTimeCommand::BeginCommand(transferQueue);

		for (const std::unique_ptr<VmaImage>& pImage : m_pImages)
		{
			// Transition 0: Layout: undefined->dstTransfer, Queue: transfer
			{
				VkImageLayout newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
				AccessMask srcAccessMask = AccessMasks::TopOfPipe::none;
				AccessMask dstAccessMask = AccessMasks::Transfer::transferWrite;
				pImage->TransitionLayout(commandBuffer, newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
			}

			// Clear image:
			VkClearColorValue clearColor = {};
			pImage->ClearColor(commandBuffer, clearColor);

			// Transition 1: Layout: transfer->shaderRead
			{
				VkImageLayout newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
				AccessMask srcAccessMask = AccessMasks::Transfer::transferWrite;
				AccessMask dstAccessMask = AccessMasks::FragmentShader::shaderRead;
				pImage->TransitionLayout(commandBuffer, newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
			}
		}

		SingleTimeCommand::EndCommand(transferQueue);
	}
	void Texture::UploadAndPrepareForSampling(StagingBuffer* pStagingBuffer)
	{
		const DeviceQueue& transferQueue = Context::GetLogicalDevice()->GetTransferQueue();
		const DeviceQueue& graphicsQueue = Context::GetLogicalDevice()->GetGraphicsQueue();
		if (transferQueue.queue != graphicsQueue.queue)
		{
			VkCommandBuffer transferCommandBuffer = SingleTimeCommand::BeginCommand(transferQueue);
			VkCommandBuffer graphicsCommandBuffer = SingleTimeCommand::BeginCommand(graphicsQueue);
			for (const std::unique_ptr<VmaImage>& pImage : m_pImages)
				RecordUploadAndPrepareForSamplingCommands(transferCommandBuffer, graphicsCommandBuffer, pStagingBuffer, pImage.get());
			SingleTimeCommand::EndLinkedCommands(transferQueue, graphicsQueue, VK_PIPELINE_STAGE_2_TRANSFER_BIT);
		}
		else
		{
			VkCommandBuffer commandBuffer = SingleTimeCommand::BeginCommand(graphicsQueue);
			for (const std::unique_ptr<VmaImage>& pImage : m_pImages)
				RecordUploadAndPrepareForSamplingCommands(commandBuffer, commandBuffer, pStagingBuffer, pImage.get());
			SingleTimeCommand::EndCommand(graphicsQueue);
		}
	}
	void Texture::UploadAndPrepareForStorage(StagingBuffer* pStagingBuffer)
	{
		for (const std::unique_ptr<VmaImage>& pImage : m_pImages)
		{
			// Transition 0: Layout: undefined->transfer, Queue: transfer
			{
				VkImageLayout newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
				AccessMask srcAccessMask = AccessMasks::TopOfPipe::none;
				AccessMask dstAccessMask = AccessMasks::Transfer::transferWrite;
				pImage->TransitionLayout(newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
			}

			// Upload: pStagingBuffer -> texture
			pStagingBuffer->UploadToTexture(Context::GetLogicalDevice()->GetTransferQueue(), pImage.get());

			// Transition 1: Layout: transfer->general, Queue: transfer->compute
			{
				VkImageLayout newLayout = VK_IMAGE_LAYOUT_GENERAL;
				VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
				VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
				AccessMask srcAccessMask = AccessMasks::Transfer::transferWrite;
				AccessMask dstAccessMask = AccessMasks::ComputeShader::memoryRead | AccessMasks::ComputeShader::memoryWrite;
				pImage->TransitionLayout(newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
			}
		}
	}
	void Texture::RecordUploadAndPrepareForSamplingCommands(VkCommandBuffer transferCommandBuffer, VkCommandBuffer graphicsCommandBuffer, StagingBuffer* pStagingBuffer, VmaImage* pImage)
	{
		// Transition 0: Layout: undefined->dstTransfer, Queue: transfer
		{
			VkImageLayout newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
			VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
			AccessMask srcAccessMask = AccessMasks::TopOfPipe::none;
			AccessMask dstAccessMask = AccessMasks::Transfer::transferWrite;
			pImage->TransitionLayout(transferCommandBuffer, newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
		}

		// Upload: pStagingBuffer -> texture
		pStagingBuffer->UploadToTexture(transferCommandBuffer, pImage);

		// Transition 1: Layout: transfer->shaderRead
		// With mipmapping: Queue: graphics
		if (pImage->GetImageSubresourceRange().levelCount > 1)
			pImage->GenerateMipmaps(graphicsCommandBuffer, pImage->GetImageSubresourceRange().levelCount);
        // Without mipmapping: Queue: transfer
		else
		{
			VkImageLayout newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
			VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
			AccessMask srcAccessMask = AccessMasks::Transfer::transferWrite;
			AccessMask dstAccessMask = AccessMasks::FragmentShader::shaderRead;
			pImage->TransitionLayout(transferCommandBuffer, newLayout, srcStage, dstStage, srcAccessMask, dstAccessMask);
		}
	}



	// Private methods:
	void Texture::UnregisterResource()
	{
		if (!m_registrationHandle.IsValid())
			return;
		bool success = s_resourceRegistry.Unregister(m_registrationHandle, this);
		if (!success)
			LOG_ERROR("Texture::UnregisterResource() failed. Resource handle ({}, {}) is not registered to this texture.", m_registrationHandle.index, m_registrationHandle.generation);
		assert(success);
		m_registrationHandle = GpuResourceHandle();
	}
	void Texture::RebindResource()
	{
		if (!m_registrationHandle.IsValid())
			return;
		bool success = s_resourceRegistry.Rebind(m_registrationHandle, this);
		if (!success)
			LOG_ERROR("Texture::RebindResource() failed. Resource handle ({}, {}) is stale.", m_registrationHandle.index, m_registrationHandle.generation);
		assert(success);
	}
}