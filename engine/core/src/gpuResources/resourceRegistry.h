#pragma once
#include "emberCoreExport.h"
#include "indexAllocator.h"
#include <concepts>
#include <cstdint>
#include <vector>



namespace emberCore
{
	// Forward declarations:
	template<typename T>
	class ResourceHandle;



	// Each resource family shares one registry across all owners and derived types.
	// For example, every Mesh resolves through ResourceRegistry<MeshResource>.
	template<typename T>
	class ResourceRegistry
	{
		// Only the family root can instantiate a registry.
		static_assert(std::same_as<T, typename T::ResourceFamily>);

		// Friends:
		friend T;
		friend class ResourceHandle<T>;

	private: // Structs:
		struct Slot
		{
			T* pResource = nullptr;
			uint32_t generation = 1;
		};

		// The Lifetime class manages a resource's registration using RAII:
		// Each resource contains a Lifetime object initialized with an invalid slot index.
		// The first call to GetHandle() registers the resource and stores its slot index.
		// Moving a resource transfers its registration and updates its address in the registry.
		// Destruction unregisters the resource and invalidates all existing handles.
		// The slot is recycled unless incrementing its generation would cause overflow.
		class EMBER_CORE_API Lifetime
		{
		private: // Members:
			uint32_t m_index = s_invalidIndex;

		public: // Methods:
			Lifetime() = default;
			~Lifetime();
			Lifetime(const Lifetime&) = delete;
			Lifetime& operator=(const Lifetime&) = delete;

			ResourceHandle<T> GetHandle(T& resource);
			void TransferFrom(Lifetime& other, T& resource) noexcept;
		};

	private: // Members:
		static constexpr uint32_t s_invalidIndex = UINT32_MAX;
		static bool s_isDestroyed;	// static owners can outlive the registry during shutdown. So we keep track if registry is already destroyed.
		emberDataStructures::IndexAllocator m_indices;
		std::vector<Slot> m_slots;

	private: // Methods:
		// Registry lifetime:
		ResourceRegistry() = default;
		~ResourceRegistry();
		ResourceRegistry(const ResourceRegistry&) = delete;
		ResourceRegistry& operator=(const ResourceRegistry&) = delete;
		static ResourceRegistry& GetInstance();

		// Resource lifetime:
		uint32_t Register(T& resource);
		void Unregister(uint32_t index) noexcept;
		void Relocate(uint32_t index, T& resource) noexcept;
		static EMBER_CORE_API T* Resolve(ResourceHandle<T> handle) noexcept;
	};
}