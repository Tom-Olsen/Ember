#pragma once
#include "componentHandle.h"
#include "entityHandle.h"
#include <unordered_map>



namespace emberEcs
{
	// Forward declarations:
	class CopyOperation;



	// Mapping between source and copy entities and components of a CopyOperation.
	// Allows remapping of references within the source to within the copy, and looking up copies afterwards.
	class CopyContext
	{
		// Friends:
		friend class CopyOperation;

	private: // Members:
		std::unordered_map<EntityHandle, EntityHandle> m_entities;
		std::unordered_map<ComponentHandle<Component>, ComponentHandle<Component>> m_components;

	public: // Methods:
		// Lookup:
		EntityHandle FindCopy(EntityHandle source) const;
		template<typename T>
		ComponentHandle<T> FindCopy(ComponentHandle<T> source) const;

		// Property copying:
		EntityHandle Remap(EntityHandle source) const;
		template<typename T>
		ComponentHandle<T> Remap(ComponentHandle<T> source) const;
	};
}
#include "copyContext.inl"