#include "entity.h"
#include "component.h"
#include "transform.h"
#include "world.h"
#include <vector>



namespace emberEcs
{
	// Public Methods:
	// Setters:
	void Entity::SetName(const std::string& name)
	{
		m_name = name;
	}
	void Entity::SetIsEnabled(bool isEnabled)
	{
		m_isEnabled = isEnabled;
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
	bool Entity::GetIsEnabled() const
	{
		return m_isEnabled;
	}
	bool Entity::GetIsActive() const
	{
		for (const Entity* pEntity = this; pEntity != nullptr; pEntity = pEntity->m_pParent)
		{
			if (!pEntity->m_isEnabled)
				return false;
		}
		return true;
	}
	ComponentHandle<Transform> Entity::GetTransform() const
	{
		const Component& transform = m_transform;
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
		Entity* pParent = parent.Get();
		if (pParent == m_pParent || (pParent == nullptr && parent != EntityHandle()))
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
			pParent->m_children.push_back(this);
		}

		// Replace old parent with new parent:
		UnlinkFromParent();
		m_pParent = pParent;
		m_transform.SetLocalToParentMatrix(localToNewParent);
	}
	void Entity::SetChild(EntityHandle child)
	{
		if (Entity* pChild = child.Get())
			pChild->SetParent(GetHandle());
	}
	void Entity::SetChildren(const std::vector<EntityHandle>& children)
	{
		for (EntityHandle child : children)
			SetChild(child);
	}
	void Entity::DetachChild(EntityHandle child)
	{
		Entity* pChild = child.Get();
		if (pChild != nullptr && pChild->m_pParent == this)
			pChild->SetParent({});
	}



	// Entity management:
	void Entity::Destroy()
	{
		World::DestroyEntity(m_entityId);
	}



	// Private Methods:
	// Constructor/Destructor:
	Entity::Entity(EntityId entityId, uint64_t runtimeId, const std::string& name, Transform& transform)
		: m_entityId(entityId), m_runtimeId(runtimeId), m_name(name), m_isEnabled(true), m_transform(transform)
	{

	}
	Entity::~Entity() = default;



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
		UnlinkFromParent();

		// Forward parent of this to children, updating the transforms:
		const Float4x4 localToParent = m_transform.GetLocalToParentMatrix();
		for (Entity* pChild : m_children)
		{
			pChild->m_pParent = m_pParent;
			if (m_pParent != nullptr)
				m_pParent->m_children.push_back(pChild);
			pChild->m_transform.SetLocalToParentMatrix(localToParent * pChild->m_transform.GetLocalToParentMatrix());
		}
		m_children.clear();
		m_pParent = nullptr;
	}
}