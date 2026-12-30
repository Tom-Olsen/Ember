#include "componentRegistry.h"
#include "component.h"
#include "entity.h"
#include "logger.h"
#include "reflection.h"
#include "transform.h"
#include "world.h"
#include <algorithm>
#include <entt/entity/registry.hpp>
#include <entt/meta/meta.hpp>
#include <stddef.h>
#include <stdexcept>
#include <utility>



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
		// Component is in registry with valid runtimeId:
		const ComponentRegistry& registry = World::s_componentRegistry;
		Component* pComponent = registry.Find(id);
		if (pComponent != nullptr && pComponent->m_runtimeId == runtimeId)
			return pComponent;

		// OnDestroy() tries to access transform component. Give access through DestructionContext:
		const DestructionContext& destruction = registry.m_destructionContext;
		if (destruction.pEntity != nullptr && destruction.transformRuntimeId == runtimeId && destruction.pEntity->m_transform.GetId() == id)
			return &destruction.pEntity->m_transform;
		return nullptr;
	}
	entt::meta_any ComponentRegistry::ResolveComponentAsMeta(ComponentId id, uint64_t runtimeId)
	{
		const ComponentRegistry& registry = World::s_componentRegistry;
		const auto it = registry.m_components.find(id);
		if (it == registry.m_components.end() || it->second.pComponent->m_runtimeId != runtimeId)
			return {};

		const ComponentEntry& entry = it->second;
		return entry.pGetComponentAsMeta(*entry.pComponent);
	}
	Component* ComponentRegistry::Find(ComponentId id) const
	{
		auto it = m_components.find(id);
		return it != m_components.end() ? it->second.pComponent : nullptr;
	}



	// Ownership:
	void ComponentRegistry::AssignIdentity(Component& component, std::string_view name)
	{
		component.m_name = name;
		component.m_componentId = World::s_nextComponentId++;
		component.m_runtimeId = World::s_nextComponentRuntimeId++;
	}
	bool ComponentRegistry::CopyOwnedResources(entt::meta_any& source, entt::meta_any& destination, CopyContext& context)
	{
		// Source type must be registered:
		const ReflectionType type = Reflection::GetType(source.type().info());
		if (!type.IsValid())
		{
			LOG_ERROR("Cannot copy unregistered component type '{}'.", source.type().info().name());
			return false;
		}

		for (const ReflectionProperty& property : type.GetProperties())
		{
			const PropertyMetadata* pMetadata = property.GetMetadata();
			if (pMetadata == nullptr || pMetadata->pMapResources == nullptr)
				continue;	// property owns no resources, nothing to do (custom structs that contain resources get misidentified as not owning any).

			// Copy serializable properties. Non-serializable resources keep what the constructor created and the copied component has to populate them itself:
			if (pMetadata->serializable && !property.Copy(source, destination, context))
			{
				LOG_ERROR("Cannot copy owned resource '{}.{}'.", type.GetName(), pMetadata->name);
				return false;
			}
			// Record the mapping from source->destination so handles can be reassigned in CopySerializableProperties().
			// Also done for non-serializable properties, as handles must never point to the original resource:
			const std::string ownerName = std::string(type.GetName()) + "." + pMetadata->name;
			if (!property.MapResources(source, destination, ownerName, context.m_resources))
			{
				LOG_ERROR("Cannot map owned resource '{}.{}'.", type.GetName(), pMetadata->name);
				return false;
			}
		}
		return true;
	}
	bool ComponentRegistry::CopySerializableProperties(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context)
	{
		const ReflectionType type = Reflection::GetType(source.type().info());
		if (!type.IsValid())
		{
			LOG_ERROR("Cannot copy unregistered component type '{}'.", source.type().info().name());
			return false;
		}

		// GetProperties also includes serializable properties inherited from base classes.
		// Owned resources are already copied by CopyOwnedResources().
		for (const ReflectionProperty& property : type.GetProperties())
		{
			const PropertyMetadata* pMetadata = property.GetMetadata();
			if (pMetadata == nullptr || !pMetadata->serializable || pMetadata->pMapResources != nullptr)
				continue;

			// Copies the value. Handles are redirected here via context.Remap(), see PropertyCopier:
			if (!property.Copy(source, destination, context))
			{
				LOG_ERROR("Cannot copy serializable property '{}.{}'.", type.GetName(), pMetadata->name);
				return false;
			}
		}
		return true;
	}
	Component* ComponentRegistry::AttachComponent(EntityHandle owner, const ComponentEntry& componentEntry)
	{
		// Validate that owning entity is still valid:
		Entity* pEntity = owner.Get();
		if (pEntity == nullptr)
		{
			DestroyComponent(componentEntry);
			return nullptr;
		}

		// Attach component to entity:
		AttachComponent(*pEntity, componentEntry);
		return componentEntry.pComponent;
	}
	void ComponentRegistry::AttachComponent(Entity& entity, const ComponentEntry& componentEntry)
	{
		// Set up component:
		Component& component = *componentEntry.pComponent;
		component.m_pEntity = &entity;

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

		// Hide the component immediately and keep it alive through running callbacks:
		m_pendingRemovals.push_back(entry);
		entry.pComponent->m_removalQueued = true;
		componentIds.erase(it);
		m_components.erase(entryIt);

		// Components queued for removal are interpreted as deactivates by Component::GetIsActive().
		// Queue its possible state transition for OnDeactivate():
		UpdateComponentActiveState(*entry.pComponent);
	}
	void ComponentRegistry::DestroyComponent(const ComponentEntry& componentEntry)
	{
		componentEntry.pErase(*m_pRegistry, componentEntry.componentKey);
		m_pRegistry->storage<entt::entity>().erase(componentEntry.componentKey);
	}
	void ComponentRegistry::DrainDestructionQueue()
	{
		while (!m_pendingRemovals.empty())
		{
			// Retrieve pending removals in order:
			const ComponentEntry entry = m_pendingRemovals.front();
			m_pendingRemovals.pop_front();

			// Component and entity references:
			Component& component = *entry.pComponent;
			Entity& entity = *component.m_pEntity;

			// Only components that received OnCreate() get OnDestroy(). A component removed before its OnCreate() ran is destroyed silently.
			if (component.m_initializationState != Component::InitializationState::pendingCreation)
			{
				// Update destruction context so entity and transform resolve during OnDestroy():
				m_destructionContext = {&component, &entity, World::s_nextRuntimeId++, World::s_nextComponentRuntimeId++};
				try
				{
					component.OnDestroy();
				}
				catch (...)
				{
					emberLogger::Logger::TerminateWithCurrentException("Component::OnDestroy");
				}
				// Clear destruction context so entity and transform stop resolving:
				m_destructionContext = {};
			}

			// Transform component is required on every entity.
			// So if a transform component gets deleted, delete the entity with it:
			DestroyComponent(entry);
			if (&component == &entity.m_transform)
				m_pendingEntities.erase(entity.GetId());
		}
	}
	entt::entity ComponentRegistry::CreateComponentKey()
	{
		if (m_pRegistry->storage<entt::entity>().free_list() == entt::entt_traits<entt::entity>::entity_mask)
			throw std::length_error("ComponentRegistry exhausted its EnTT component keys.");
		return m_pRegistry->create();
	}



	// Callbacks:
	void ComponentRegistry::InitializeComponent(Component& component)
	{
		BeginInitialization(component);
		CompleteInitialization(component);
	}
	void ComponentRegistry::BeginInitialization(Component& component)
	{
		if (component.m_removalQueued)
			return;
		component.OnCreate();
		component.m_initializationState = Component::InitializationState::pendingActivation;
	}
	void ComponentRegistry::CompleteInitialization(Component& component)
	{
		if (component.m_removalQueued)
			return;
		component.m_initializationState = Component::InitializationState::initialized;
		UpdateComponentActiveState(component);
		DispatchActivationChanges();
	}
	void ComponentRegistry::UpdateComponentActiveState(Component& component)
	{
		// Only initialized components can update active state:
		if (component.m_initializationState != Component::InitializationState::initialized)
			return;

		// Active state did not change:
		const bool isActive = component.GetIsActive();
		if (isActive == component.m_isActive)
			return;

		// Active state changed, queue respective callback:
		m_activationChanges.push_back({&component, isActive});
		component.m_isActive = isActive;
		if (isActive)
			component.m_activationPhase = m_updatePhase;
	}
	void ComponentRegistry::UpdateSubtreeComponentActiveStates(const Entity& entity)
	{
		// Update active state of all attached components:
		for (ComponentId componentId : entity.m_componentIds)
			UpdateComponentActiveState(*Find(componentId));
		// Recursively activate state of all child entities:
		for (const Entity* pChild : entity.m_children)
			UpdateSubtreeComponentActiveStates(*pChild);
	}


	// Callback dispatch:
	void ComponentRegistry::DispatchActivationChanges()
	{
		// Record all affected components before running callbacks that can change the hierarchy again.
		while (!m_activationChanges.empty())
		{
			const ActivationChange change = m_activationChanges.front();
			m_activationChanges.pop_front();
			if (change.isActive)
				change.pComponent->OnActivate();
			else
				change.pComponent->OnDeactivate();
		}
	}
	void ComponentRegistry::Dispatch(const std::vector<Callback>& callbacks)
	{
		m_updatePhase++;
		const size_t callbackCount = callbacks.size();
		for (size_t i = 0; i < callbackCount; i++)
			callbacks[i](*m_pRegistry, m_updatePhase);
	}
}