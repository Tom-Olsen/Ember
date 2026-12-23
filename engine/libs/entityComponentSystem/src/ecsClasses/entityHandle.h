#pragma once
#include "entityId.h"
#include <cstddef>
#include <functional>
#include <stdint.h>



namespace emberEcs
{
	// Forward declarations:
	class Component;
	class Entity;



	class EntityHandle
	{
		// Friends:
		friend class Component;
		friend class Entity;
		friend struct std::hash<EntityHandle>;

	private: // Members:
		EntityId m_entityId = 0;
		uint64_t m_runtimeId = 0;

	public: // Methods:
		// Constructor:
		EntityHandle() = default;

		// Access:
		bool IsValid() const;
		Entity* Get() const;
		Entity* operator->() const;

		// Comparison:
		bool operator==(const EntityHandle& other) const = default;

	private: // Methods:
		// Constructor:
		EntityHandle(EntityId entityId, uint64_t runtimeId);
	};
}



// Hash support for unordered containers:
template<>
struct std::hash<emberEcs::EntityHandle>
{
	std::size_t operator()(const emberEcs::EntityHandle& handle) const;
};