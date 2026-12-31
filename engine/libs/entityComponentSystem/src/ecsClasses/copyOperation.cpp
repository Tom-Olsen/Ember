#include "copyOperation.h"
#include "component.h"
#include "entity.h"
#include "scene.h"
#include "transform.h"
#include "world.h"
#include <entt/meta/meta.hpp>
#include <functional>
#include <stdexcept>
#include <utility>



namespace emberEcs
{
	// Private Methods:
	// Copy operation:
	void CopyOperation::AddRoot(const Entity& source, Entity* pNewParent, bool includeChildren)
	{
		// Add source entity as a new root:
		const std::size_t rootIndex = m_entities.size();
		m_rootIndices.push_back(rootIndex);
		Scene* pScene = pNewParent != nullptr ? &pNewParent->m_scene : &source.m_scene;
		m_entities.push_back({source.GetHandle(), s_rootIndex, pScene, pNewParent != nullptr ? pNewParent->GetHandle() : EntityHandle()});

		// Record the root and, if includeChildren, all its descendants breadth-first, with their components.
		// m_entities grows inside the loop as children are appended.
		for (std::size_t i = rootIndex; i < m_entities.size(); i++)
		{
			const Entity* pEntity = m_entities[i].source.Get();
			if (pEntity == nullptr)
				continue;

			// Record all components in attachment order and remember the Transform for entity construction:
			const Transform* pTransform = pEntity->GetTransform().Get();
			for (ComponentHandle<Component> component : pEntity->GetComponents())
			{
				if (component.Get() == pTransform)
					m_entities[i].transformIndex = m_components.size();
				m_components.push_back({component, i});
			}
			if (m_entities[i].transformIndex == s_noIndex)
				throw std::logic_error("CopyOperation::AddRoot() could not find the entity's Transform.");

			// Add children if requested:
			if (includeChildren)
			{
				for (EntityHandle child : pEntity->GetChildren())
					m_entities.push_back({child, i, pScene});
			}
		}
	}
	std::vector<EntityHandle> CopyOperation::Execute(CopyContext* pCopyContext)
	{
		if (pCopyContext != nullptr)
			*pCopyContext = {};
		if (!World::s_isInitialized || !RootsValid())
			return {};

		// Construct entities and components, do not attach anything yet, failure can be undone:
		if (!ConstructComponents() || !ConstructEntities() || !CopyProperties() || !RootsValid())
		{
			Release();
			return {};
		}

		// Attach components and entities, rebuildin the hierarchy in the copy:
		AttachComponents();
		AttachEntities();

		// Init: OnCreate() for all components -> OnActivate() on all active components:
		Initialize();

		// Prepare output and return it:
		std::vector<EntityHandle> roots;
		roots.reserve(m_rootIndices.size());
		for (std::size_t rootIndex : m_rootIndices)
			roots.push_back(m_entities[rootIndex].copy);
		if (pCopyContext != nullptr)
			*pCopyContext = std::move(m_context);
		return roots;
	}
	bool CopyOperation::RootsValid() const
	{
		for (std::size_t rootIndex : m_rootIndices)
		{
			const EntityEntry& root = m_entities[rootIndex];
			if (!root.source.IsValid() || root.pScene->m_isDestructionQueued || (root.newParent != EntityHandle() && !root.newParent.IsValid()))
				return false;
		}
		return true;
	}
	bool CopyOperation::ConstructEntities()
	{
		m_context.m_entities.reserve(m_entities.size());

		for (EntityEntry& entry : m_entities)
		{
			const Entity* pSource = entry.source.Get();
			if (pSource == nullptr)
				return false;

			// Construct entity (does not attach transform yet):
			Transform& transform = static_cast<Transform&>(*m_components[entry.transformIndex].copy.pComponent);
			entry.pCopy = entry.pScene->ConstructEntity(pSource->GetName(), transform, pSource->GetIsEnabled());
			entry.copy = entry.pCopy->GetHandle();

			// Double copy detected, abort:
			if (!m_context.m_entities.emplace(entry.source, entry.copy).second)
				return false;
		}
		return true;
	}
	bool CopyOperation::ConstructComponents()
	{
		m_context.m_components.reserve(m_components.size());

		for (ComponentEntry& entry : m_components)
		{
			const Component* pSource = entry.source.Get();
			if (pSource == nullptr)
				return false;

			// Copy component (not attached to entity yet):
			const EntityEntry& owner = m_entities[entry.entityIndex];
			const ComponentRegistry::ComponentEntry& source = owner.source->m_scene.m_componentRegistry.m_components.at(pSource->GetId());
			entry.copy = std::invoke(source.pConstruct, owner.pScene->m_componentRegistry);
			Component& copy = *entry.copy.pComponent;

			// Double copy detected, abort:
			if (!m_context.m_components.emplace(entry.source, copy.GetHandle()).second)
				return false;
		}
		return true;
	}
	bool CopyOperation::CopyProperties()
	{
		// Copy owned resources of all components first, so every copy is known before any handle gets remapped:
		for (const ComponentEntry& entry : m_components)
		{
			entt::meta_any source = entry.source.GetComponentAsMeta();
			entt::meta_any destination = entry.copy.pGetComponentAsMeta(*entry.copy.pComponent);
			if (!source || !ComponentRegistry::CopyOwnedResources(source, destination, m_context))
				return false;
		}

		// Redirect the shadow material handle and bindings of copied MaterialResources to the copied resources:
		m_context.m_resources.RemapMaterials();

		// Copy all other Serializable() properties with their reflected copy methods.
		// Handles are remapped via m_context: targets inside the copy point to their copies.
		for (const ComponentEntry& entry : m_components)
		{
			const entt::meta_any source = entry.source.GetComponentAsMeta();
			entt::meta_any destination = entry.copy.pGetComponentAsMeta(*entry.copy.pComponent);
			if (!source || !ComponentRegistry::CopySerializableProperties(source, destination, m_context))
				return false;
		}
		return true;
	}
	void CopyOperation::Release()
	{
		// Release the constructed slots without lifecycle callbacks. 
		// The unattached entities are freed with this object.
		for (auto it = m_components.rbegin(); it != m_components.rend(); it++)
		{
			if (it->copy.pComponent != nullptr)
				m_entities[it->entityIndex].pScene->m_componentRegistry.DestroyComponent(it->copy);
		}
	}
	void CopyOperation::AttachComponents()
	{
		for (const ComponentEntry& entry : m_components)
			m_entities[entry.entityIndex].pScene->m_componentRegistry.AttachComponent(*m_entities[entry.entityIndex].pCopy, entry.copy);
	}
	void CopyOperation::AttachEntities()
	{
		// Parents precede their children in the recorded order.
		for (EntityEntry& entry : m_entities)
		{
			Entity* pParent = entry.parentIndex == s_rootIndex ? entry.newParent.Get() : m_entities[entry.parentIndex].copy.Get();
			entry.pScene->AttachEntity(std::move(entry.pCopy), pParent);
		}
	}
	void CopyOperation::Initialize()
	{
		// All copies finish OnCreate() before any receives OnActivate().
		// Components removed by a peer, including those of destroyed entities, are skipped.
		for (const ComponentEntry& entry : m_components)
			m_entities[entry.entityIndex].pScene->m_componentRegistry.BeginInitialization(*entry.copy.pComponent);		// triggers OnCreate().
		for (const ComponentEntry& entry : m_components)
			m_entities[entry.entityIndex].pScene->m_componentRegistry.CompleteInitialization(*entry.copy.pComponent);	// triggers OnActivate() on active components.
	}
}