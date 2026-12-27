#pragma once
#include "buffer.h"
#include "emberCoreExport.h"
#include <cstdint>
#include <string>
#include <vector>



namespace emberCore
{
	// Forward declarations:
	template<typename T>
	class BufferTypedResource;
	template<typename T>
	using BufferTyped = ResourceHandle<BufferTypedResource<T>>;



	// Buffer with elements of type T. Counts elements instead of bytes.
	template<typename T>
	class EMBER_CORE_API BufferTypedResource : public BufferResource
	{
	public: // Methods:
		// Constructor/Destructor:
		BufferTypedResource();
		BufferTypedResource(uint32_t count, const std::string& name, emberCommon::BufferUsage usage);
		~BufferTypedResource() override;

		// Non-copyable:
		BufferTypedResource(const BufferTypedResource&) = delete;
		BufferTypedResource& operator=(const BufferTypedResource&) = delete;

		// Movable:
		BufferTypedResource(BufferTypedResource&& other) noexcept;
		BufferTypedResource& operator=(BufferTypedResource&& other) noexcept;

		// Copy:
		BufferTypedResource Copy() const;

		// Upload/Download:
		void Upload(const T* pSrc, uint64_t count);
		void Upload(const std::vector<T>& src);
		void Download(T* pDst, uint64_t count);
		void Download(std::vector<T>& dst);
	};
}