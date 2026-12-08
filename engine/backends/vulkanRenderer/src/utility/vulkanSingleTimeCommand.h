#pragma once
#include <string>
#include <vulkan/vulkan.h>



// Forward declarations:
typedef struct VkCommandPool_T* VkCommandPool;
typedef struct VkCommandBuffer_T* VkCommandBuffer;
typedef struct VkFence_T* VkFence;
typedef struct VkSemaphore_T* VkSemaphore;



namespace vulkanRendererBackend
{
	// Forward declarations:
	struct DeviceQueue;



	class SingleTimeCommand
	{
	private: // Members:
		static bool s_isInitialized;
		static VkCommandPool s_graphicsPool;
		static VkCommandPool s_presentPool;
		static VkCommandPool s_computePool;
		static VkCommandPool s_transferPool;
		static VkCommandBuffer s_graphicsBuffer;
		static VkCommandBuffer s_presentBuffer;
		static VkCommandBuffer s_computeBuffer;
		static VkCommandBuffer s_transferBuffer;
		static const DeviceQueue* s_graphicsDeviceQueue;
		static const DeviceQueue* s_presentDeviceQueue;
		static const DeviceQueue* s_computeDeviceQueue;
		static const DeviceQueue* s_transferDeviceQueue;
		static VkFence s_graphicsFence;
		static VkFence s_presentFence;
		static VkFence s_computeFence;
		static VkFence s_transferFence;
		static VkSemaphore s_semaphore;

	public: // Methods:
		static void Init();
		static void Clear();

		// Getters:
		static VkCommandBuffer& BeginCommand(const DeviceQueue& queue);
		static void EndCommand(const DeviceQueue& queue);
		static void EndCommandAndSynchronizeQueues(const DeviceQueue& queue, VkPipelineStageFlags2 waitDstStageMask);
		static void EndLinkedCommands(const DeviceQueue& firstQueue, const DeviceQueue& secondQueue, VkPipelineStageFlags2 waitDstStageMask);

	private: // Methods
		static VkCommandBuffer* FindCommandBuffer(const DeviceQueue& queue);
		static VkCommandPool* FindCommandPool(const DeviceQueue& queue);
		static VkFence* FindFence(const DeviceQueue& queue);

		// Delete all constructors:
		SingleTimeCommand() = delete;
		SingleTimeCommand(const SingleTimeCommand&) = delete;
		SingleTimeCommand& operator=(const SingleTimeCommand&) = delete;
		SingleTimeCommand(SingleTimeCommand&&) = delete;
		SingleTimeCommand& operator=(SingleTimeCommand&&) = delete;
		~SingleTimeCommand() = delete;
	};
}