#include "tripleBuffer.h"
#include "emberMath.h"
#include <string>
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	template<typename T>
	TripleBufferResource<T>::TripleBufferResource()
	{

	}
	template<typename T>
	TripleBufferResource<T>::TripleBufferResource(uint32_t count, const std::string& name, emberCommon::BufferUsage usage)
	{
		for (uint32_t i = 0; i < bufferCount; i++)
			m_buffers[i] = BufferTypedResource<T>(count, name + "[" + std::to_string(i) + "]", usage);
	}
	template<typename T>
	TripleBufferResource<T>::~TripleBufferResource()
	{

	}



	// Movable:
	template<typename T>
	TripleBufferResource<T>::TripleBufferResource(TripleBufferResource&& other) noexcept
		: m_buffers(std::move(other.m_buffers))
	{
		m_lifetime.TransferFrom(other.m_lifetime, *this);
	}
	template<typename T>
	TripleBufferResource<T>& TripleBufferResource<T>::operator=(TripleBufferResource&& other) noexcept
	{
		if (this == &other)
			return *this;

		m_buffers = std::move(other.m_buffers);
		m_lifetime.TransferFrom(other.m_lifetime, *this);
		return *this;
	}



	// Copy:
	template<typename T>
	TripleBufferResource<T> TripleBufferResource<T>::Copy() const
	{
		TripleBufferResource copy;
		for (uint32_t i = 0; i < bufferCount; i++)
			copy.m_buffers[i] = m_buffers[i].Copy();
		return copy;
	}



	// Getters:
	template<typename T>
	TripleBuffer<T> TripleBufferResource<T>::GetHandle() &
	{
		return m_lifetime.GetHandle(*this);
	}
	template<typename T>
	std::string TripleBufferResource<T>::GetName(uint32_t bufferIndex) const
	{
		return m_buffers[bufferIndex % bufferCount].GetName();
	}
	template<typename T>
	uint64_t TripleBufferResource<T>::GetSize(uint32_t bufferIndex) const
	{
		uint32_t wrappedIndex = bufferIndex % bufferCount;
		return m_buffers[wrappedIndex].IsEmpty() ? 0 : m_buffers[wrappedIndex].GetSize();
	}
	template<typename T>
	uint32_t TripleBufferResource<T>::GetCount(uint32_t bufferIndex) const
	{
		uint32_t wrappedIndex = bufferIndex % bufferCount;
		return m_buffers[wrappedIndex].IsEmpty() ? 0 : m_buffers[wrappedIndex].GetCount();
	}
	template<typename T>
	uint32_t TripleBufferResource<T>::GetElementSize() const
	{
		return sizeof(T);
	}
	template<typename T>
	bool TripleBufferResource<T>::IsEmpty() const
	{
		for (uint32_t i = 0; i < bufferCount; i++)
			if (m_buffers[i].IsEmpty())
				return true;
		return false;
	}
	template<typename T>
	BufferTyped<T> TripleBufferResource<T>::GetBuffer(uint32_t bufferIndex)
	{
		return m_buffers[bufferIndex % bufferCount];
	}



	// Upload/Download:
	template<typename T>
	void TripleBufferResource<T>::Upload(uint32_t bufferIndex, const T* pSrc, uint64_t count)
	{
		m_buffers[bufferIndex % bufferCount].Upload(pSrc, count);
	}
	template<typename T>
	void TripleBufferResource<T>::Upload(uint32_t bufferIndex, const std::vector<T>& src)
	{
		m_buffers[bufferIndex % bufferCount].Upload(src);
	}
	template<typename T>
	void TripleBufferResource<T>::Download(uint32_t bufferIndex, T* pDst, uint64_t count)
	{
		m_buffers[bufferIndex % bufferCount].Download(pDst, count);
	}
	template<typename T>
	void TripleBufferResource<T>::Download(uint32_t bufferIndex, std::vector<T>& dst)
	{
		m_buffers[bufferIndex % bufferCount].Download(dst);
	}



	// Explicit template instantiations:
	template class TripleBufferResource<int>;
	template class TripleBufferResource<Int2>;
	template class TripleBufferResource<Int3>;
	template class TripleBufferResource<uint32_t>;
	template class TripleBufferResource<Uint2>;
	template class TripleBufferResource<Uint3>;
	template class TripleBufferResource<float>;
	template class TripleBufferResource<Float2>;
	template class TripleBufferResource<Float3>;
	template class TripleBufferResource<Float4>;
	template class TripleBufferResource<Float2x2>;
	template class TripleBufferResource<Float2x3>;
	template class TripleBufferResource<Float3x2>;
	template class TripleBufferResource<Float3x3>;
	template class TripleBufferResource<Float4x4>;
}