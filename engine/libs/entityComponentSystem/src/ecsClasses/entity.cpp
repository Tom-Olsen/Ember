#include "entity.h"
#include "component.h"
#include "entityHandle.h"
#include "transform.h"
#include "world.h"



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
		return m_isEnabled;
	}
	ComponentHandle<Transform> Entity::GetTransform() const
	{
		const Component& transform = m_transform;
		return ComponentHandle<Transform>(transform.m_componentId, transform.m_runtimeId);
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
}