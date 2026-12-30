#pragma once
#include "componentHandle.h"
#include "entityHandle.h"
#include "resourceMap.h"
#include <unordered_map>



namespace emberEcs
{
	// Forward declarations:
	class ComponentRegistry;
	class CopyOperation;



	// Mapping between source and copy entities, components and the resources owned by them of a CopyOperation.
	// Allows remapping of references within the source to within the copy, and looking up copies afterwards.
	class CopyContext
	{
		// Friends:
		friend class ComponentRegistry;
		friend class CopyOperation;

	private: // Members:
		std::unordered_map<EntityHandle, EntityHandle> m_entities;
		std::unordered_map<ComponentHandle<Component>, ComponentHandle<Component>> m_components;
		emberCore::ResourceMap m_resources;

	public: // Methods:
		// Lookup:
		EntityHandle FindCopy(EntityHandle source) const;
		template<typename T>
		ComponentHandle<T> FindCopy(ComponentHandle<T> source) const;
		template<typename T>
		emberCore::ResourceHandle<T> FindCopy(emberCore::ResourceHandle<T> source) const;
		const emberCore::ResourceMap& GetResourceMap() const;

		// Property copying:
		EntityHandle Remap(EntityHandle source) const;
		template<typename T>
		ComponentHandle<T> Remap(ComponentHandle<T> source) const;
		template<typename T>
		emberCore::ResourceHandle<T> Remap(emberCore::ResourceHandle<T> source) const;
	};
}
#include "copyContext.inl"