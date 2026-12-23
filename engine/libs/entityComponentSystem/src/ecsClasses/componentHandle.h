#pragma once
#include "componentId.h"
#include <cstddef>
#include <functional>
#include <stdint.h>



// Forward declarations:
namespace entt
{
	class meta_any;
}



namespace emberEcs
{
	// Forward declarations:
	class Component;
	class CopyContext;
	class Entity;



	template<typename T>
	class ComponentHandle
	{
		// Friends:
		friend class Component;
		friend class CopyContext;
		friend class Entity;
		friend struct std::hash<ComponentHandle>;

	private: // Members:
		ComponentId m_componentId = 0;
		uint64_t m_runtimeId = 0;

	public: // Methods:
		// Constructor:
		ComponentHandle() = default;

		// Access:
		bool IsValid() const;
		T* Get() const;
		T* operator->() const;
		entt::meta_any GetComponentAsMeta() const;

		// Comparison:
		bool operator==(const ComponentHandle& other) const = default;

	private: // Methods:
		// Constructor:
		ComponentHandle(ComponentId componentId, uint64_t runtimeId);

		// Access:
		Component* Resolve() const;
	};
}



// Hash support for unordered containers:
template<typename T>
struct std::hash<emberEcs::ComponentHandle<T>>
{
	std::size_t operator()(const emberEcs::ComponentHandle<T>& handle) const;
};
#include "componentHandle.inl"