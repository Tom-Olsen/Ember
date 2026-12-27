#include "vulkanBuffer.h"
#include "logger.h"
#include "vmaBuffer.h"
#include "vulkanContext.h"
#include "vulkanDeviceQueue.h"
#include "vulkanGpuResourceRegistry.h"
#include "vulkanLogicalDevice.h"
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
	GpuResourceRegistry<Buffer> Buffer::s_resourceRegistry;



	// Public Methods:
	// Constructor/Destructor:
	Buffer::Buffer()
		: m_registrationHandle(s_resourceRegistry.Register(this))
	{

	}
	Buffer::~Buffer()
	{
		UnregisterResource();
	}



	// Movable:
	Buffer::Buffer(Buffer&& other) noexcept
		: m_count(other.m_count)
		, m_elementSize(other.m_elementSize)
		, m_size(other.m_size)
		, m_pBuffer(std::move(other.m_pBuffer))
		, m_registrationHandle(other.m_registrationHandle)
	{
		RebindResource();
		other.m_registrationHandle = GpuResourceHandle();
	}
	Buffer& Buffer::operator=(Buffer&& other) noexcept
	{
		if (this != &other)
		{
			UnregisterResource();
			m_count = other.m_count;
			m_elementSize = other.m_elementSize;
			m_size = other.m_size;
			m_pBuffer = std::move(other.m_pBuffer);
			m_registrationHandle = other.m_registrationHandle;
			RebindResource();
			other.m_registrationHandle = GpuResourceHandle();
		}
		return *this;
	}



	// Getters:
	uint64_t Buffer::GetSize() const
	{
		return m_size;
	}
	uint32_t Buffer::GetCount() const
	{
		return m_count;
	}
	uint32_t Buffer::GetElementSize() const
	{
		return m_elementSize;
	}
	VmaBuffer* const Buffer::GetVmaBuffer() const
	{
		return m_pBuffer.get();
	}



	// Data transfer:
	void Buffer::Upload(const void* pSrc, uint64_t size)
	{
		size = std::min(size, m_size);
		if (size == 0)
			return;
		if (!pSrc)
			throw std::invalid_argument("Buffer::Upload(...) source is nullptr.");
		if (!Context::IsDeviceIdle())
			Context::WaitDeviceIdle();
		StagingBuffer stagingBuffer(size);
		stagingBuffer.SetData(pSrc, size);
		stagingBuffer.UploadToBuffer(this, Context::GetLogicalDevice()->GetTransferQueue());
	}
	void Buffer::Download(void* pDst, uint64_t size)
	{
		size = std::min(size, m_size);
		if (size == 0)
			return;
		if (!pDst)
			throw std::invalid_argument("Buffer::Download(...) destination is nullptr.");
		if (!Context::IsDeviceIdle())
			Context::WaitDeviceIdle();
		StagingBuffer stagingBuffer(size);
		stagingBuffer.DownloadFromBuffer(this, Context::GetLogicalDevice()->GetTransferQueue());
		stagingBuffer.GetData(pDst, size);
	}
	void Buffer::CopyTo(emberBackendInterface::IBuffer& destination) const
	{
		// Validate destination buffer:
		Buffer& destinationBuffer = dynamic_cast<Buffer&>(destination);
		if (&destinationBuffer == this || destinationBuffer.GetSize() != GetSize())
			throw std::invalid_argument("Buffer::CopyTo(...) requires a separate buffer with the same size.");

		// Begin single time command on graphics queue:
		const DeviceQueue& graphicsQueue = Context::GetLogicalDevice()->GetGraphicsQueue();
		const VkCommandBuffer commandBuffer = SingleTimeCommand::BeginCommand(graphicsQueue);

		// Make earlier graphics queue writes visible to the copy:
		VkBufferMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		barrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.buffer = m_pBuffer->GetVkBuffer();
		barrier.size = m_size;
		VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		dependency.bufferMemoryBarrierCount = 1;
		dependency.pBufferMemoryBarriers = &barrier;
		vkCmdPipelineBarrier2(commandBuffer, &dependency);

		// Copy command:
		const VkBufferCopy region{0, 0, m_size};
		vkCmdCopyBuffer(commandBuffer, m_pBuffer->GetVkBuffer(), destinationBuffer.m_pBuffer->GetVkBuffer(), 1, &region);

		// Make the copied data visible to later graphics queue work.
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
		barrier.buffer = destinationBuffer.m_pBuffer->GetVkBuffer();
		vkCmdPipelineBarrier2(commandBuffer, &dependency);

		// End single time command:
		SingleTimeCommand::EndCommandAndSynchronizeQueues(graphicsQueue, VK_PIPELINE_STAGE_2_COPY_BIT);
	}



	// Debugging:
	void Buffer::SetDebugName(const std::string& name)
	{
		m_pBuffer->SetDebugName(name);
	}



	// Backend only:
	void Buffer::Upload(VkCommandBuffer vkCommandBuffer, void* pSrc, uint64_t size)
	{
		size = std::min(size, m_size);
		StagingBuffer stagingBuffer(size);
		stagingBuffer.SetData(pSrc, size);
		stagingBuffer.UploadToBuffer(vkCommandBuffer, this);
	}
	void Buffer::Download(VkCommandBuffer vkCommandBuffer, void* pDst, uint64_t size)
	{
		size = std::min(size, m_size);
		StagingBuffer stagingBuffer(size);
		stagingBuffer.DownloadFromBuffer(vkCommandBuffer, this);
		stagingBuffer.GetData(pDst, size);
	}



	// Private methods:
	void Buffer::UnregisterResource()
	{
		if (!m_registrationHandle.IsValid())
			return;
		bool success = s_resourceRegistry.Unregister(m_registrationHandle, this);
		if (!success)
			LOG_ERROR("Buffer::UnregisterResource() failed. Resource handle ({}, {}) is not registered to this buffer.", m_registrationHandle.index, m_registrationHandle.generation);
		assert(success);
		m_registrationHandle = GpuResourceHandle();
	}
	void Buffer::RebindResource()
	{
		if (!m_registrationHandle.IsValid())
			return;
		bool success = s_resourceRegistry.Rebind(m_registrationHandle, this);
		if (!success)
			LOG_ERROR("Buffer::RebindResource() failed. Resource handle ({}, {}) is stale.", m_registrationHandle.index, m_registrationHandle.generation);
		assert(success);
	}
}