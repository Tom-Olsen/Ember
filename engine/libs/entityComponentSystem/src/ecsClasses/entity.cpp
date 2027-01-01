#include "entity.h"
#include "component.h"
#include "componentRegistry.h"
#include "copyOperation.h"
#include "scene.h"
#include "transform.h"
#include "world.h"
#include <algorithm>
#include <stddef.h>
#include <utility>



namespace emberEcs
{
	// Public Methods:
	// Setters:
	void Entity::SetName(const std::string& name)
	{
		m_name = name;
	}
	void Entity::SetScene(SceneHandle scene)
	{
		Scene* pScene = scene.Get();
		if (m_isDestructionQueued || pScene == nullptr || pScene == m_pScene)
			return;

		Reattach(nullptr, *pScene, m_transform.GetLocalToWorldMatrix());
	}
	void Entity::SetIsEnabled(bool isEnabled)
	{
		if (m_isEnabled == isEnabled || m_isDestructionQueued)
			return;

		// Check if active state changes:
		const bool wasActive = GetIsActive();
		m_isEnabled = isEnabled;
		if (wasActive != GetIsActive())
		{
			// Update active state of all components of this entity and of all children and all their components:
			ComponentRegistry& registry = World::s_componentRegistry;
			registry.UpdateSubtreeComponentActiveStates(*this);
			registry.DispatchActivationChanges();
		}
	}



	// Getters:
	EntityId Entity::GetId() const
	{
		return m_entityId;
	}
	EntityHandle Entity::GetHandle() const
	{
		return EntityHandle(m_entityId, m_runtimeId);
	}
	const std::string& Entity::GetName() const
	{
		return m_name;
	}
	SceneHandle Entity::GetScene() const
	{
		return m_pScene->GetHandle();
	}
	bool Entity::GetIsEnabled() const
	{
		return m_isEnabled;
	}
	bool Entity::GetIsActive() const
	{
		for (const Entity* pEntity = this; pEntity != nullptr; pEntity = pEntity->m_pParent)
		{
			// Entities marked for destruction also count as deactivated!
			if (!pEntity->m_isEnabled || pEntity->m_isDestructionQueued)
				return false;
		}
		return m_pScene->m_isEnabled;
	}
	ComponentHandle<Transform> Entity::GetTransform() const
	{
		const Component& transform = m_transform;
		// Access to temporary ComponentHandle<Transform> via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = World::s_componentRegistry.m_destructionContext;
		if (m_isDestructionQueued && destruction.pEntity == this)
			return ComponentHandle<Transform>(transform.m_componentId, destruction.transformRuntimeId);

		// Normal access:
		return ComponentHandle<Transform>(transform.m_componentId, transform.m_runtimeId);
	}



	// Hierarchy:
	EntityHandle Entity::GetParent() const
	{
		return m_pParent != nullptr ? m_pParent->GetHandle() : EntityHandle();
	}
	std::vector<EntityHandle> Entity::GetChildren() const
	{
		std::vector<EntityHandle> children;
		children.reserve(m_children.size());
		for (const Entity* pChild : m_children)
			children.push_back(pChild->GetHandle());
		return children;
	}
	std::vector<EntityHandle> Entity::GetAncestors() const
	{
		std::vector<EntityHandle> ancestors;
		for (const Entity* pAncestor = m_pParent; pAncestor != nullptr; pAncestor = pAncestor->m_pParent)
			ancestors.push_back(pAncestor->GetHandle());
		return ancestors;
	}
	void Entity::SetParent(EntityHandle parent)
	{
		// Can't set a parent for entity that is queued for destruction:
		if (m_isDestructionQueued)
			return;

		Entity* pParent = parent.Get();
		// New parent can't be old parent:
		if (pParent == m_pParent)
			return;
		// Entity without a parent can't have its parent be invalidated:
		if (pParent == nullptr && parent != EntityHandle())
			return;
		// Finish destruction of old parent first:
		if (pParent != nullptr && pParent->m_isDestructionQueued)
			return;

		// Cycles prevention: rejecting this entity and its descendants as parents.
		for (const Entity* pAncestor = pParent; pAncestor != nullptr; pAncestor = pAncestor->m_pParent)
		{
			if (pAncestor == this)
				return;
		}

		// Convert this transform to new parents local space:
		Float4x4 localToNewParent = m_transform.GetLocalToWorldMatrix();
		if (pParent != nullptr)
		{
			const Float4x4 parentWorldToLocal = pParent->m_transform.GetWorldToLocalMatrix();
			if (parentWorldToLocal == Float4x4::zero)
				return;
			localToNewParent = parentWorldToLocal * localToNewParent;
		}

		// The parent picks the scene:
		Reattach(pParent, pParent != nullptr ? *pParent->m_pScene : *m_pScene, localToNewParent);
	}
	void Entity::SetChild(EntityHandle child)
	{
		if (Entity* pChild = child.Get())
			pChild->SetParent(GetHandle());
	}
	void Entity::SetChildren(const std::vector<EntityHandle>& children)
	{
		const EntityHandle parent = GetHandle();
		for (EntityHandle child : children)
		{
			// Reparenting a child can trigger callbacks that queue the parent for destruction.
			Entity* pParent = parent.Get();
			if (pParent == nullptr)
				return;
			pParent->SetChild(child);
		}
	}
	void Entity::DetachChild(EntityHandle child)
	{
		Entity* pChild = child.Get();
		if (pChild != nullptr && pChild->m_pParent == this)
			pChild->SetParent({});
	}



	// Entity management:
	EntityHandle Entity::Copy(Entity* pNewParent) const
	{
		return Copy(pNewParent, nullptr);
	}
	EntityHandle Entity::Copy(Entity* pNewParent, CopyContext* pCopyContext) const
	{
		CopyOperation copy;
		copy.AddRoot(*this, pNewParent, true);
		const std::vector<EntityHandle> roots = copy.Execute(pCopyContext);
		return !roots.empty() && roots.front().IsValid() ? roots.front() : EntityHandle();
	}
	EntityHandle Entity::CopyWithoutChildren(Entity* pNewParent) const
	{
		return CopyWithoutChildren(pNewParent, nullptr);
	}
	EntityHandle Entity::CopyWithoutChildren(Entity* pNewParent, CopyContext* pCopyContext) const
	{
		CopyOperation copy;
		copy.AddRoot(*this, pNewParent, false);
		const std::vector<EntityHandle> roots = copy.Execute(pCopyContext);
		return !roots.empty() && roots.front().IsValid() ? roots.front() : EntityHandle();
	}
	void Entity::Destroy()
	{
		m_pScene->DestroyEntity(m_entityId);
	}
	void Entity::DestroyAndReparentChildren()
	{
		m_pScene->DestroyEntityAndReparentChildren(m_entityId);
	}



	// Components:
	std::vector<ComponentHandle<Component>> Entity::GetComponents() const
	{
		std::vector<ComponentHandle<Component>> handles;
		for (ComponentId id : m_componentIds)
		{
    		const Component* pComponent = World::s_componentRegistry.Find(id);
    		if (pComponent != nullptr)
    		    handles.push_back(ComponentHandle<Component>(id, pComponent->m_runtimeId));
		}
		return handles;
	}


	// Private Methods:
	// Constructor/Destructor:
	Entity::Entity(Scene& scene, EntityId entityId, uint64_t runtimeId, const std::string& name, Transform& transform, bool isEnabled)
		: m_pScene(&scene)
		, m_entityId(entityId)
		, m_runtimeId(runtimeId)
		, m_name(name)
		, m_isEnabled(isEnabled)
		, m_transform(transform)
	{

	}
	Entity::~Entity() = default;



	// Search:
	bool Entity::Matches(ActivityFilter filter) const
	{
		return filter == ActivityFilter::all || GetIsActive() == (filter == ActivityFilter::active);
	}



	// Hierarchy:
	void Entity::UnlinkFromParent()
	{
		if (m_pParent != nullptr)
			std::erase(m_pParent->m_children, this);
	}
	void Entity::RemoveFromHierarchy()
	{
		// Make space in parent for children of this:
		if (m_pParent != nullptr)
			m_pParent->m_children.reserve(m_pParent->m_children.size() - 1 + m_children.size());

		// Remove this entity from its parent's child list.
		// Keep m_pParent so OnDestroy() can still read this entity's world transform.
		UnlinkFromParent();

		// Forward parent of this to children, updating the transforms:
		const Float4x4 localToParent = m_transform.GetLocalToParentMatrix();
		for (Entity* pChild : m_children)
		{
			pChild->m_pParent = m_pParent;
			if (m_pParent != nullptr)
				m_pParent->m_children.push_back(pChild);
			pChild->m_transform.SetLocalToParentMatrix(localToParent * pChild->m_transform.GetLocalToParentMatrix());
			World::s_componentRegistry.UpdateSubtreeComponentActiveStates(*pChild);
		}
		m_children.clear();
	}
	std::vector<Entity*> Entity::GetSubtree()
	{
		std::vector<Entity*> subtree{this};
		for (size_t i = 0; i < subtree.size(); i++)
		{
			const std::vector<Entity*>& children = subtree[i]->m_children;
			subtree.insert(subtree.end(), children.begin(), children.end());
		}
		return subtree;
	}
	void Entity::Reattach(Entity* pParent, Scene& scene, const Float4x4& localToParent)
	{
		const bool wasActive = GetIsActive();

		// Replace old parent with new parent:
		UnlinkFromParent();
		m_pParent = pParent;
		if (m_pParent != nullptr)
			m_pParent->m_children.push_back(this);
		m_transform.SetLocalToParentMatrix(localToParent);

		// This entity and its descendants follow into the new scene:
		if (&scene != m_pScene)
			scene.AdoptSubtree(*this);

		// Active state changed:
		if (wasActive != GetIsActive())
		{
			// Update active state of all components of this entity and of all children and all their components:
			ComponentRegistry& registry = World::s_componentRegistry;
			registry.UpdateSubtreeComponentActiveStates(*this);
			registry.DispatchActivationChanges();
		}
	}
}