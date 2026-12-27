#include "bufferTyped.h"
#include "emberMath.h"



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	template<typename T>
	BufferTypedResource<T>::BufferTypedResource() = default;
	template<typename T>
	BufferTypedResource<T>::BufferTypedResource(uint32_t count, const std::string& name, emberCommon::BufferUsage usage)
		: BufferResource(count, sizeof(T), name, usage)
	{

	}
	template<typename T>
	BufferTypedResource<T>::~BufferTypedResource() = default;



	// Movable:
	template<typename T>
	BufferTypedResource<T>::BufferTypedResource(BufferTypedResource&& other) noexcept = default;
	template<typename T>
	BufferTypedResource<T>& BufferTypedResource<T>::operator=(BufferTypedResource&& other) noexcept = default;



	// Copy:
	template<typename T>
	BufferTypedResource<T> BufferTypedResource<T>::Copy() const
	{
		if (IsEmpty())
			return {};

		BufferTypedResource copy(GetCount(), GetName(), GetUsage());
		CopyContentTo(copy);
		return copy;
	}



	// Upload/Download:
	template<typename T>
	void BufferTypedResource<T>::Upload(const T* pSrc, uint64_t count)
	{
		BufferResource::Upload(pSrc, count * sizeof(T));
	}
	template<typename T>
	void BufferTypedResource<T>::Upload(const std::vector<T>& src)
	{
		Upload(src.data(), src.size());
	}
	template<typename T>
	void BufferTypedResource<T>::Download(T* pDst, uint64_t count)
	{
		BufferResource::Download(pDst, count * sizeof(T));
	}
	template<typename T>
	void BufferTypedResource<T>::Download(std::vector<T>& dst)
	{
		Download(dst.data(), dst.size());
	}



	// Explicit template instantiations:
	template class BufferTypedResource<int>;
	template class BufferTypedResource<Int2>;
	template class BufferTypedResource<Int3>;
	template class BufferTypedResource<uint32_t>;
	template class BufferTypedResource<Uint2>;
	template class BufferTypedResource<Uint3>;
	template class BufferTypedResource<float>;
	template class BufferTypedResource<Float2>;
	template class BufferTypedResource<Float3>;
	template class BufferTypedResource<Float4>;
	template class BufferTypedResource<Float2x2>;
	template class BufferTypedResource<Float2x3>;
	template class BufferTypedResource<Float3x2>;
	template class BufferTypedResource<Float3x3>;
	template class BufferTypedResource<Float4x4>;
}