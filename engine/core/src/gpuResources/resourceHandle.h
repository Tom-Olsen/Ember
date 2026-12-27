#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>



namespace emberCore
{
	// Forward declarations:
	class ResourceMap;
	template<typename T>
	class ResourceRegistry;



	template<typename T>
	class ResourceHandle
	{
		// Friends:
		template<typename U>
		friend class ResourceHandle;
		friend class ResourceMap;
		friend class ResourceRegistry<T>;
		friend struct std::hash<ResourceHandle<T>>;

	private: // Members:
		uint32_t m_index = 0;
		uint32_t m_generation = 0;

	public: // Methods:
		// Constructors:
		ResourceHandle() = default;
		ResourceHandle(T& resource)
		{
			// Each family root defines ResourceFamily, e.g. MeshResource names itself.
			// Derived resources inherit that alias and share the root's registry.
			using Family = typename T::ResourceFamily;
			const ResourceHandle<Family> handle = static_cast<Family&>(resource).GetHandle();
			m_index = handle.m_index;
			m_generation = handle.m_generation;
		}
		template<typename U>
		requires std::derived_from<U, T> && std::same_as<typename U::ResourceFamily, typename T::ResourceFamily>
		ResourceHandle(const ResourceHandle<U>& other) noexcept
			: m_index(other.m_index), m_generation(other.m_generation)
		{
		}

		// Access:
		bool IsValid() const noexcept
		{
			return Get() != nullptr;
		}
		bool IsValidAndNotEmpty() const
		{
			const T* pResource = Get();
			return pResource != nullptr && !pResource->IsEmpty();
		}
		T* Get() const noexcept
		{
			using Family = typename T::ResourceFamily;
			if constexpr (std::same_as<T, Family>)
				return ResourceRegistry<Family>::Resolve(*this);
			else
				return dynamic_cast<T*>(ResourceHandle<Family>(*this).Get());
		}
		T* operator->() const noexcept
		{
			return Get();
		}

		// Comparison:
		bool operator==(const ResourceHandle& other) const = default;

	private: // Methods:
		// Constructor:
		ResourceHandle(uint32_t index, uint32_t generation)
			: m_index(index), m_generation(generation)
		{
		}
	};
}



// Hash support for unordered containers:
template<typename T>
struct std::hash<emberCore::ResourceHandle<T>>
{
	std::size_t operator()(const emberCore::ResourceHandle<T>& handle) const noexcept
	{
		return std::hash<uint64_t>{}((static_cast<uint64_t>(handle.m_generation) << 32) | handle.m_index);
	}
};