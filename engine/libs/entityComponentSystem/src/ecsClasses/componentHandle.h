#pragma once
#include "componentId.h"
#include <stdint.h>



namespace emberEcs
{
	// Forward declarations:
	class Component;
	class Entity;



	template<typename T>
	class ComponentHandle
	{
		// Friends:
		friend class Component;
		friend class Entity;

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

		// Comparison:
		bool operator==(const ComponentHandle& other) const = default;

	private: // Methods:
		// Constructor:
		ComponentHandle(ComponentId componentId, uint64_t runtimeId);

		// Access:
		Component* Resolve() const;
	};
}
#include "componentHandle.inl"