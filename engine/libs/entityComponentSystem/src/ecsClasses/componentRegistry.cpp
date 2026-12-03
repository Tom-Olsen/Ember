#include "componentRegistry.h"
#include "component.h"
#include "entity.h"
#include "transform.h"
#include "world.h"
#include <algorithm>
#include <entt/entity/registry.hpp>
#include <stdexcept>



namespace emberEcs
{
	// Private Methods:
	// Constructor/Destructor:
	ComponentRegistry::ComponentRegistry()
		: m_pRegistry(std::make_unique<entt::registry>())
	{

	}
	ComponentRegistry::~ComponentRegistry()
	{

	}


	// Move assignment: (needed for reinitializing World static ComponentRegistry)
	ComponentRegistry& ComponentRegistry::operator=(ComponentRegistry&& other) noexcept = default;



	// Lookup:
	Component* ComponentRegistry::Resolve(ComponentId id, uint64_t runtimeId)
	{
		Component* pComponent = World::s_componentRegistry.Find(id);
		return pComponent != nullptr && pComponent->m_runtimeId == runtimeId ? pComponent : nullptr;
	}
	Component* ComponentRegistry::Find(ComponentId id) const
	{
		auto it = m_components.find(id);
		return it != m_components.end() ? it->second.pComponent : nullptr;
	}



	// Ownership:
	void ComponentRegistry::AttachComponent(Entity& entity, const ComponentEntry& componentEntry, std::string_view name)
	{
		// Set up component:
		Component& component = *componentEntry.pComponent;
		component.m_name = name;
		component.m_componentId = World::s_nextComponentId++;
		component.m_runtimeId = World::s_nextComponentRuntimeId++;
		component.m_entity = entity.GetHandle();

		// Add the component to the Entity and keep track of it in the ComponentRegistry:
		entity.m_componentIds.push_back(component.m_componentId);
		m_components.emplace(component.m_componentId, componentEntry);
	}
	void ComponentRegistry::RemoveComponent(Entity& entity, ComponentId componentId)
	{
		auto it = std::find(entity.m_componentIds.begin(), entity.m_componentIds.end(), componentId);
		if (it != entity.m_componentIds.end())
			RemoveComponentAt(entity.m_componentIds, it);
	}
	void ComponentRegistry::RemoveAllComponents(Entity& entity)
	{
		// Transform must be first component attached to entity.
		// If its not, rotate it to the front. If it doesn't exist, throw.
		std::vector<ComponentId>& componentIds = entity.m_componentIds;
		const ComponentId transformId = entity.m_transform.GetId();
		if (componentIds.empty() || componentIds.front() != transformId)
		{
			auto transformIt = std::find(componentIds.begin(), componentIds.end(), transformId);
			if (transformIt == componentIds.end())
				throw std::logic_error("ComponentRegistry::RemoveAllComponents() could not find the entity's Transform.");
				std::rotate(componentIds.begin(), transformIt, transformIt + 1);
		}

		// Remove all components in reversed attachement order and only keep the Transform:
		while (componentIds.size() > 1)
			RemoveComponentAt(componentIds, componentIds.end() - 1);
	}
	void ComponentRegistry::RemoveComponentAt(std::vector<ComponentId>& componentIds, std::vector<ComponentId>::iterator it)
	{
		auto entryIt = m_components.find(*it);
		const ComponentEntry entry = entryIt->second;

		// Keep the typed pool stable until iteration ends, but hide the component immediately:
		if (m_isDispatching)
			m_pendingRemovals.push_back(entry);
		entry.pComponent->m_removalQueued = true;

		// Remove component entry from state vectors:
		componentIds.erase(it);
		m_components.erase(entryIt);

		// Destroy component immediatly if not dispatching. Else its deferred to end of frame:
		if (!m_isDispatching)
			DestroyComponent(entry);
	}
	void ComponentRegistry::DestroyComponent(const ComponentEntry& componentEntry)
	{
		componentEntry.pErase(*m_pRegistry, componentEntry.componentKey);
		m_pRegistry->storage<entt::entity>().erase(componentEntry.componentKey);
	}
	entt::entity ComponentRegistry::CreateComponentKey()
	{
		if (m_pRegistry->storage<entt::entity>().free_list() == entt::entt_traits<entt::entity>::entity_mask)
			throw std::length_error("ComponentRegistry exhausted its EnTT component keys.");
		return m_pRegistry->create();
	}



	// Callbacks:
	void ComponentRegistry::Dispatch(const std::vector<Callback>& callbacks)
	{
		// Invoke callbacks (= one of Start/Update/etc...) for all existing component instances:
		const size_t callbackCount = callbacks.size();
		m_isDispatching = true;
		uint64_t runtimeIdOnDispatch = World::s_nextComponentRuntimeId;
		for (size_t i = 0; i < callbackCount; i++)
			callbacks[i](*m_pRegistry, runtimeIdOnDispatch);
		m_isDispatching = false;

		// Deferred destruction (will be handeled differently in final ECS version):
		for (const ComponentEntry& entry : m_pendingRemovals)
			DestroyComponent(entry);
		m_pendingRemovals.clear();
		m_pendingEntities.clear();
	}
}