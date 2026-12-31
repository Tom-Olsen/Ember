#pragma once
#include "componentRegistry.h"
#include "copyContext.h"
#include <cstddef>
#include <memory>
#include <string>
#include <vector>



namespace emberEcs
{
	// Forward declarations:
	class Entity;
	class Scene;



	// Manages the copy process of entities. One CopyOperation instance holds the context of one copy operation.
	// A single operation can copy multiple root entities with their subtrees, up to all roots of several scenes.
	// References between entities of the same operation are remapped to their copies; all other references are kept.
	class CopyOperation
	{
		// Friends:
		friend class Entity;

	private: // Structs:
		struct EntityEntry
		{
			EntityHandle source;
			std::size_t parentIndex;				// index of the parent entry, s_rootIndex for roots.
			Scene* pScene;							// destination scene, stays in memory until World::OnDestroy().
			EntityHandle newParent;					// roots only: destination parent, empty for none.
			std::size_t transformIndex = s_noIndex;	// index of the entity's Transform entry in m_components.
			std::unique_ptr<Entity> pCopy;			// owns the new entity until AttachEntities() moves it into the World.
			EntityHandle copy;						// handle to the new entity, resolves only after AttachEntities().
		};
		struct ComponentEntry
		{
			ComponentHandle<Component> source;
			std::size_t entityIndex;					// index of the owning entity entry.
			ComponentRegistry::ComponentEntry copy{};	// registry slot of the new component, empty until ConstructComponents().
		};

	private: // Members:
		static constexpr std::size_t s_noIndex = static_cast<std::size_t>(-1);
		static constexpr std::size_t s_rootIndex = s_noIndex;
		CopyContext m_context;
		std::vector<EntityEntry> m_entities;		// one per entity being copied.
		std::vector<ComponentEntry> m_components;	// one per component being copied.
		std::vector<std::size_t> m_rootIndices;		// index of each root added via AddRoot() into m_entities.

	private: // Methods:
		// Copy operation:
		void AddRoot(const Entity& source, Entity* pNewParent, bool includeChildren);
		std::vector<EntityHandle> Execute(CopyContext* pCopyContext);
		bool RootsValid() const;
		bool ConstructEntities();
		bool ConstructComponents();
		bool CopyProperties();
		void Release();
		void AttachComponents();
		void AttachEntities();
		void Initialize();
	};
}