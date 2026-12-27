#pragma once
#include "iBuffer.h"
#include "vulkanGpuResourceHandle.h"
#include "vulkanRendererExport.h"
#include <memory>
#include <string>



// Forward declarations:
typedef struct VkCommandBuffer_T* VkCommandBuffer;



namespace vulkanRendererBackend
{
	// Forward declarations:
	class BufferHandle;
	class VmaBuffer;
	template<typename T>
	class GpuResourceRegistry;



	/// <summary>
	/// Polymorphic parent class for different kinds of gpu buffers.
	/// Each derivative handles a different type of VkBuffer.
	/// The buffers differ in: <para/>
	/// -VkBufferUsageFlags			=> uniform, storage, ... <para/>
	/// -VmaMemoryUsage				=> prefer host/device, ... <para/>
	/// -VmaAllocationCreateFlags	=> mapped, host access, ...
	/// </summary>
	class VULKAN_RENDERER_API Buffer : public emberBackendInterface::IBuffer
	{
		// Friends:
		friend class BufferHandle;

	private: // Static members:
		static GpuResourceRegistry<Buffer> s_resourceRegistry;

	protected: // Members:
		uint32_t m_count;
		uint32_t m_elementSize;	// in bytes.
		uint64_t m_size;		// m_size = m_count * m_elementSize.
		std::unique_ptr<VmaBuffer> m_pBuffer;
		GpuResourceHandle m_registrationHandle;

	public: // Methods:
		// Constructor/Destructor:
		Buffer();
		virtual ~Buffer();

		// Non-copyable:
		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;

		// Movable:
		Buffer(Buffer&&) noexcept;
		Buffer& operator=(Buffer&&) noexcept;

		// Getters:
		uint64_t GetSize() const override;
		uint32_t GetCount() const override;
		uint32_t GetElementSize() const override;
		VmaBuffer* const GetVmaBuffer() const;

		// Data transfer:
		void Upload(const void* pSrc, uint64_t size) override;
		void Download(void* pDst, uint64_t size) override;
		void CopyTo(emberBackendInterface::IBuffer& destination) const override;

		// Debugging:
		void SetDebugName(const std::string& name) override;

		// Backend only:
		void Upload(VkCommandBuffer vkCommandBuffer, void* pSrc, uint64_t size);
		void Download(VkCommandBuffer vkCommandBuffer, void* pDst, uint64_t size);

	private: // Methods:
		void UnregisterResource();
		void RebindResource();
	};
}