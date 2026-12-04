#include "component.h"
#include "componentRegistry.h"
#include "entity.h"
#include "world.h"



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	Component::Component()
		: m_componentId(0), m_runtimeId(0) , m_isEnabled(true), m_removalQueued(false)
	{

	}
	Component::~Component()
	{

	}



	// Setters:
	void Component::SetIsEnabled(bool isEnabled)
	{
		// Skip if state does not change or component not queued for removal:
		if (m_isEnabled == isEnabled || m_removalQueued)
			return;

		// Only enable/disable component, active/deactive changes in UpdateComponentActiveState:
		m_isEnabled = isEnabled;
		if (m_isCreated)
		{
			ComponentRegistry& registry = World::s_componentRegistry;
			registry.UpdateComponentActiveState(*this);
			registry.DispatchActivationChanges();
		}
	}



	// Getters:
	ComponentId Component::GetId() const
	{
		return m_componentId;
	}
	const std::string& Component::GetName() const
	{
		return m_name;
	}
	bool Component::GetIsEnabled() const
	{
		return m_isEnabled;
	}
	bool Component::GetIsActive() const
	{
		return m_isEnabled && !m_removalQueued && m_pEntity != nullptr && m_pEntity->GetIsActive();
	}
	EntityHandle Component::GetEntity() const
	{
		// Invalid handle when called form component constructor:
		if (m_pEntity == nullptr)
			return {};

		// Access to temporary EntityHandle via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = World::s_componentRegistry.m_destructionContext;
		if (destruction.pComponent == this)
			return EntityHandle(m_pEntity->GetId(), destruction.entityRuntimeId);

		// Normal access:
		return m_pEntity->GetHandle();
	}
	ComponentHandle<Transform> Component::GetTransform() const
	{
		// Access to temporary ComponentHandle<Transform> via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = World::s_componentRegistry.m_destructionContext;
		if (destruction.pComponent == this)
			return ComponentHandle<Transform>(m_pEntity->GetTransform().m_componentId, destruction.transformRuntimeId);

		// Normal access:
		const Entity* pEntity = GetEntity().Get();
		return pEntity != nullptr ? pEntity->GetTransform() : ComponentHandle<Transform>();
	}
}