#pragma once
#include "commonBufferUsage.h"
#include "emberCoreExport.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include <cstdint>
#include <memory>
#include <string>



// Forward decleration:
namespace emberBackendInterface
{
	class IBuffer;
}



namespace emberCore
{
	// Forward declarations:
	class BufferResource;
	using Buffer = ResourceHandle<BufferResource>;



	class EMBER_CORE_API BufferResource
	{
		// Friends:
		friend class CallProperties;
		friend class Compute;
		friend class InstanceBufferResource;
		friend class Renderer;
		friend class ResourceMap;
		friend class Shader;

	public: // Types:
		using ResourceFamily = BufferResource;

	private: // Members:
		std::string m_name;
		emberCommon::BufferUsage m_usage = emberCommon::BufferUsage::storage;
		std::unique_ptr<emberBackendInterface::IBuffer> m_pIBuffer;
		ResourceRegistry<BufferResource>::Lifetime m_lifetime;

	public: // Methods:
		// Constructor/Destructor:
		BufferResource();
		BufferResource(uint32_t count, uint32_t elementSize, const std::string& name, emberCommon::BufferUsage usage);
		virtual ~BufferResource();

		// Non-copyable:
		BufferResource(const BufferResource&) = delete;
		BufferResource& operator=(const BufferResource&) = delete;

		// Movable:
		BufferResource(BufferResource&& other) noexcept;
		BufferResource& operator=(BufferResource&& other) noexcept;

		// Copy:
		BufferResource Copy() const;

		// Getters:
		Buffer GetHandle() &;	// only callable by l-value buffers.
		std::string GetName() const;
		uint64_t GetSize() const;
		uint32_t GetCount() const;
		uint32_t GetElementSize() const;
		emberCommon::BufferUsage GetUsage() const;
		bool IsEmpty() const;

		// Upload/Download:
		void Upload(const void* pSrc, uint64_t size);
		void Download(void* pDst, uint64_t size);

	protected: // Methods:
		// Constructor:
		BufferResource(emberBackendInterface::IBuffer* pIBuffer, const std::string& name, emberCommon::BufferUsage usage);	// takes ownership of pIBuffer

		// Copy:
		void CopyContentTo(BufferResource& destination) const;

	private: // Methods:
		// Backend access:
		emberBackendInterface::IBuffer* GetInterfaceHandle() const;
	};
}