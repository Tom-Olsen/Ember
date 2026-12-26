#include "resourceRegistry.h"
#include "buffer.h"
#include "computeShader.h"
#include "emberMath.h"
#include "material.h"
#include "mesh.h"
#include "resourceHandle.h"
#include "texture.h"
#include "tripleBuffer.h"
#include <concepts>
#include <limits>



namespace emberCore
{
	// Static members:
	template<typename T>
	bool ResourceRegistry<T>::s_isDestroyed = false;



	// Lifetime:
	// Public Methods:
	template<typename T>
	ResourceRegistry<T>::Lifetime::~Lifetime()
	{
		if (m_index != s_invalidIndex && !s_isDestroyed)
			GetInstance().Unregister(m_index);
	}
	template<typename T>
	ResourceHandle<T> ResourceRegistry<T>::Lifetime::GetHandle(T& resource)
	{
		if (s_isDestroyed)
			return {};

		ResourceRegistry& registry = GetInstance();
		if (m_index == s_invalidIndex)
			m_index = registry.Register(resource);
		return ResourceHandle<T>(m_index, registry.m_slots[m_index].generation);
	}
	template<typename T>
	void ResourceRegistry<T>::Lifetime::TransferFrom(Lifetime& other, T& resource) noexcept
	{
		// A source without handles only provides new content, so handles to the destination stay valid:
		if (s_isDestroyed || this == &other || other.m_index == s_invalidIndex)
			return;

		// Handles to the source follow it to its new address and replace those of the destination:
		if (m_index != s_invalidIndex)
			GetInstance().Unregister(m_index);
		m_index = other.m_index;
		other.m_index = s_invalidIndex;
		GetInstance().Relocate(m_index, resource);
	}



	// ResourceRegistry:
	// Private Methods:
	// Registry lifetime:
	template<typename T>
	ResourceRegistry<T>::~ResourceRegistry()
	{
		s_isDestroyed = true;
	}
	template<typename T>
	ResourceRegistry<T>& ResourceRegistry<T>::GetInstance()
	{
		// Only the family root can instantiate a registry.
		// Checked here because template resources are still incomplete when the registry class itself is instantiated.
		static_assert(std::same_as<T, typename T::ResourceFamily>);

		static ResourceRegistry registry;
		return registry;
	}



	// Resource lifetime:
	template<typename T>
	uint32_t ResourceRegistry<T>::Register(T& resource)
	{
		const uint32_t index = m_indices.Allocate();
		if (index == m_slots.size())
    		m_slots.emplace_back();

		m_slots[index].pResource = &resource;
		return index;
	}
	template<typename T>
	void ResourceRegistry<T>::Unregister(uint32_t index) noexcept
	{
		Slot& slot = m_slots[index];
		slot.pResource = nullptr;

		// Never recycle a slot whose generation would overflow.
		// Otherwise, expired handles could become valid again.
		if (slot.generation != std::numeric_limits<uint32_t>::max())
		{
			slot.generation++;
			m_indices.Free(index);
		}
	}
	template<typename T>
	void ResourceRegistry<T>::Relocate(uint32_t index, T& resource) noexcept
	{
		m_slots[index].pResource = &resource;
	}
	template<typename T>
	T* ResourceRegistry<T>::Resolve(ResourceHandle<T> handle) noexcept
	{
		if (handle.m_generation == 0 || s_isDestroyed)
			return nullptr;
		const ResourceRegistry& registry = GetInstance();
		if (handle.m_index >= registry.m_slots.size())
			return nullptr;
		const Slot& slot = registry.m_slots[handle.m_index];
		return slot.generation == handle.m_generation ? slot.pResource : nullptr;
	}



	// Explicit template instantiations:
	template class ResourceRegistry<BufferResource>;
	template class ResourceRegistry<ComputeShaderResource>;
	template class ResourceRegistry<MaterialResource>;
	template class ResourceRegistry<MeshResource>;
	template class ResourceRegistry<TextureResource>;
	template class ResourceRegistry<TripleBufferResource<int>>;
	template class ResourceRegistry<TripleBufferResource<Int2>>;
	template class ResourceRegistry<TripleBufferResource<Int3>>;
	template class ResourceRegistry<TripleBufferResource<uint32_t>>;
	template class ResourceRegistry<TripleBufferResource<Uint2>>;
	template class ResourceRegistry<TripleBufferResource<Uint3>>;
	template class ResourceRegistry<TripleBufferResource<float>>;
	template class ResourceRegistry<TripleBufferResource<Float2>>;
	template class ResourceRegistry<TripleBufferResource<Float3>>;
	template class ResourceRegistry<TripleBufferResource<Float4>>;
	template class ResourceRegistry<TripleBufferResource<Float2x2>>;
	template class ResourceRegistry<TripleBufferResource<Float2x3>>;
	template class ResourceRegistry<TripleBufferResource<Float3x2>>;
	template class ResourceRegistry<TripleBufferResource<Float3x3>>;
	template class ResourceRegistry<TripleBufferResource<Float4x4>>;
}