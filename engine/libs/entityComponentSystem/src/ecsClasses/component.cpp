#include "component.h"
#include "componentRegistry.h"
#include "entity.h"
#include "reflection.h"
#include "scene.h"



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
		if (m_isEnabled == isEnabled || m_removalQueued || (!isEnabled && !CanDisable()))
			return;

		// Only enable/disable component, active/deactive changes in UpdateComponentActiveState:
		m_isEnabled = isEnabled;
		if (m_initializationState == InitializationState::initialized)
		{
			ComponentRegistry& registry = m_pEntity->m_scene.m_componentRegistry;
			registry.UpdateComponentActiveState(*this);
			registry.DispatchActivationChanges();
		}
	}



	// Getters:
	ComponentId Component::GetId() const
	{
		return m_componentId;
	}
	ComponentHandle<Component> Component::GetHandle() const
	{
		return ComponentHandle<Component>(m_componentId, m_runtimeId);
	}
	const std::string& Component::GetName() const
	{
		return m_name;
	}
	std::string_view Component::GetClassName() const
	{
		const std::string_view name = m_name;
		uint32_t templateDepth = 0;
		for (std::string_view::size_type end = name.size(); end > 1; end--)
		{
			const char character = name[end - 1];
			if (character == '>')
				templateDepth++;
			else if (character == '<' && templateDepth > 0)
				templateDepth--;
			else if (templateDepth == 0 && character == ':' && name[end - 2] == ':')
				return name.substr(end);
		}

		return name;
	}
	bool Component::GetIsEnabled() const
	{
		return m_isEnabled;
	}
	bool Component::CanDisable() const
	{
		return true;
	}
	bool Component::GetIsActive() const
	{
		return m_isEnabled && !m_removalQueued && m_pEntity != nullptr && m_pEntity->GetIsActive();
	}
	SceneHandle Component::GetScene() const
	{
		return m_pEntity != nullptr ? m_pEntity->m_scene.GetHandle() : SceneHandle();
	}
	EntityHandle Component::GetEntity() const
	{
		// Invalid handle when called from component constructor:
		if (m_pEntity == nullptr)
			return {};

		// Access to temporary EntityHandle via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = m_pEntity->m_scene.m_componentRegistry.m_destructionContext;
		if (destruction.pComponent == this)
			return EntityHandle(m_pEntity->GetId(), destruction.entityRuntimeId);

		// Normal access:
		return m_pEntity->GetHandle();
	}
	ComponentHandle<Transform> Component::GetTransform() const
	{
		// Access to temporary ComponentHandle<Transform> via DestructionContext for access during OnDestroy():
		if (m_pEntity != nullptr && m_pEntity->m_scene.m_componentRegistry.m_destructionContext.pComponent == this)
			return ComponentHandle<Transform>(m_pEntity->GetTransform().m_componentId, m_pEntity->m_scene.m_componentRegistry.m_destructionContext.transformRuntimeId);

		// Normal access:
		const Entity* pEntity = GetEntity().Get();
		return pEntity != nullptr ? pEntity->GetTransform() : ComponentHandle<Transform>();
	}



	// Reflection callback:
	void Component::RegisterReflection()
	{
		if (Reflection::IsRegistered<Component>())
			return;

		Reflection::Register<Component>()
			.Property<&Component::GetIsEnabled, &Component::SetIsEnabled>("isEnabled").Serializable();
	}
}