#pragma once
#include "bufferTyped.h"
#include "emberCoreExport.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>



namespace emberCore
{
	// Forward declarations:
	template<typename T>
	class TripleBufferResource;
	template<typename T>
	using TripleBuffer = ResourceHandle<TripleBufferResource<T>>;



	// Owns three buffers of equal size, e.g. for physics data that is written while another copy is drawn.
	template<typename T>
	class EMBER_CORE_API TripleBufferResource
	{
	public: // Types:
		// Own registry, as TripleBufferResource doesn't inherit from BufferResource, but owns multiple buffers instead.
		using ResourceFamily = TripleBufferResource;

	public: // Constants:
		static constexpr uint32_t bufferCount = 3;

	private: // Members:
		std::array<BufferTypedResource<T>, bufferCount> m_buffers;
		typename ResourceRegistry<TripleBufferResource>::Lifetime m_lifetime;

	public: // Methods:
		// Constructor/Destructor:
		TripleBufferResource();
		TripleBufferResource(uint32_t count, const std::string& name, emberCommon::BufferUsage usage);
		~TripleBufferResource();

		// Non-copyable:
		TripleBufferResource(const TripleBufferResource&) = delete;
		TripleBufferResource& operator=(const TripleBufferResource&) = delete;

		// Movable:
		TripleBufferResource(TripleBufferResource&& other) noexcept;
		TripleBufferResource& operator=(TripleBufferResource&& other) noexcept;

		// Copy: (all three buffers)
		TripleBufferResource Copy() const;

		// Getters:
		TripleBuffer<T> GetHandle() &;	// only callable by l-value triple buffers.
		std::string GetName(uint32_t bufferIndex = 0) const;
		uint64_t GetSize(uint32_t bufferIndex = 0) const;
		uint32_t GetCount(uint32_t bufferIndex = 0) const;
		uint32_t GetElementSize() const;
		bool IsEmpty() const;
		BufferTyped<T> GetBuffer(uint32_t bufferIndex);

		// Upload/Download:
		void Upload(uint32_t bufferIndex, const T* pSrc, uint64_t count);
		void Upload(uint32_t bufferIndex, const std::vector<T>& src);
		void Download(uint32_t bufferIndex, T* pDst, uint64_t count);
		void Download(uint32_t bufferIndex, std::vector<T>& dst);
	};
}