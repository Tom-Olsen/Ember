#include "vulkanInstanceBuffer.h"
#include "instanceData.h"
#include "vmaBuffer.h"
#include "vulkanContext.h"
#include "vulkanLogicalDevice.h"
#include "vulkanSingleTimeCommand.h"
#include <stdexcept>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Public methods:
	// Constructor/Destructor:
	InstanceBuffer::InstanceBuffer(uint32_t count)
		: StorageBuffer(count, sizeof(emberCommon::InstanceData))
		, m_pHistoryBuffer(std::make_unique<StorageBuffer>(count, static_cast<uint32_t>(sizeof(emberCommon::InstanceData))))
		, m_initFrameIndex(UINT64_MAX)
		, m_lastFrameIndex(UINT64_MAX)
	{

	}
	InstanceBuffer::~InstanceBuffer()
	{

	}



	// Copy:
	void InstanceBuffer::Copy(emberBackendInterface::IInstanceBuffer& destination) const
	{
		// Validate destination buffer:
		InstanceBuffer& destinationBuffer = dynamic_cast<InstanceBuffer&>(destination);
		if (&destinationBuffer == this || destinationBuffer.GetCount() != GetCount())
			throw std::invalid_argument("InstanceBuffer::Copy requires a separate buffer with the same instance count.");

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

		// Copz command:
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



	// History:
	bool InstanceBuffer::HasHistory() const
	{
		return m_initFrameIndex < Context::GetAbsoluteFrameIndex();
	}
	emberBackendInterface::IBuffer& InstanceBuffer::GetBufferOld()
	{
		if (HasHistory())
			return *m_pHistoryBuffer;
		return *this;
	}
	void InstanceBuffer::ResetHistory()
	{
		uint64_t absoluteFrameIndex = Context::GetAbsoluteFrameIndex();
		if (m_lastFrameIndex == absoluteFrameIndex)
			m_initFrameIndex = absoluteFrameIndex;	// copy alread queued. Will serve as initialization once executed.
		else
			m_initFrameIndex = UINT64_MAX;			// invalidate initialization.
	}



	// History copy requests:
	void InstanceBuffer::DispatchCopyToOldBuffer(emberBackendInterface::ICompute::IQueue& queue)
	{
		using emberCommon::ComputeBarrierFlag;
		using emberCommon::PipelineStage;

		uint64_t absoluteFrameIndex = Context::GetAbsoluteFrameIndex();
		if (m_lastFrameIndex == absoluteFrameIndex)
			return;
		PipelineStage stages = PipelineStage::vertexShader | PipelineStage::computeShader | PipelineStage::copy;

		// Make current instance data readable by the copy:
		queue.DispatchBufferBarrier(this, stages,
			ComputeBarrierFlag::shaderRead | ComputeBarrierFlag::shaderWrite | ComputeBarrierFlag::transferWrite,
			PipelineStage::copy, ComputeBarrierFlag::transferRead);
		// Finish reading old instance data before overwriting it:
		queue.DispatchBufferBarrier(m_pHistoryBuffer.get(), stages,
			ComputeBarrierFlag::shaderRead | ComputeBarrierFlag::transferRead | ComputeBarrierFlag::transferWrite,
			PipelineStage::copy, ComputeBarrierFlag::transferWrite);

		queue.DispatchBufferCopy(this, m_pHistoryBuffer.get(), m_size);

		// Make the copied data readable by the next frame's vertex shaders:
		queue.DispatchBufferBarrier(m_pHistoryBuffer.get(), PipelineStage::copy, ComputeBarrierFlag::transferWrite,
			PipelineStage::vertexShader, ComputeBarrierFlag::shaderRead);
		// Finish copying current data before subsequent updates can overwrite it:
		queue.DispatchBufferBarrier(this, stages,
			ComputeBarrierFlag::shaderRead | ComputeBarrierFlag::shaderWrite | ComputeBarrierFlag::transferRead | ComputeBarrierFlag::transferWrite,
			stages, ComputeBarrierFlag::transferWrite | ComputeBarrierFlag::shaderRead | ComputeBarrierFlag::shaderWrite);

		// Initialization:
		if (m_initFrameIndex == UINT64_MAX)
			m_initFrameIndex = absoluteFrameIndex;
		m_lastFrameIndex = absoluteFrameIndex;
	}



	// Debugging:
	void InstanceBuffer::SetDebugName(const std::string& name)
	{
		StorageBuffer::SetDebugName(name);
		m_pHistoryBuffer->SetDebugName(name + "_Old");
	}
}