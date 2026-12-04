#pragma once
#include "entity.h"
#include "component.h"
#include "componentRegistry.inl"
#include "entityHandle.h"
#include "transform.h"
#include "world.h"
#include <entt/core/type_info.hpp>
#include <type_traits>
#include <typeinfo>
#include <utility>



namespace emberEcs
{
	// Components:
	template<typename T>
	inline bool Entity::HasComponent() const
	{
		return GetComponent<T>().IsValid();
	}
	template<typename T>
	inline ComponentHandle<T> Entity::GetComponent(uint32_t index) const
	{
		uint32_t componentIndex = 0;
		for (ComponentId id : m_componentIds)
		{
		    const ComponentHandle<T> handle = FindComponent<T>(id);	// returns invalid handle on type T missmatch.
			// Only concider components with corret type T:
		    if (handle != ComponentHandle<T>())
			{
				// Hit: return the ComponentHandle:
		    	if (componentIndex == index)
		    	    return handle;
				// Miss: index does not match yet, keep searching:
		    	componentIndex++;
			}
		}
		// index was out of range, return invalid ComponentHandle:
		return {};
	}
	template<typename T>
	inline std::vector<ComponentHandle<T>> Entity::GetComponents() const
	{
		std::vector<ComponentHandle<T>> handles;
		for (ComponentId id : m_componentIds)
		{
			const ComponentHandle<T> handle = FindComponent<T>(id);
			if (handle != ComponentHandle<T>())
				handles.push_back(handle);
		}
		return handles;
	}
	template<typename T, typename... Args>
	inline ComponentHandle<T> Entity::AddComponent(Args&&... args)
	{
		static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

		// Each entity holds one Transform component by default. Can't add a second one:
		if constexpr (std::is_base_of_v<Transform, T>)
			return {};
		else
		{
			// Can't add to entity that is queued for destruction:
			if (m_isDestructionQueued)
				return {};

			// Preserve the owner handle across component construction:
			const EntityHandle owner = GetHandle();
			const ComponentRegistry::ComponentEntry componentEntry = World::s_componentRegistry.Construct<T>(std::forward<Args>(args)...);

			// Destroy the unattached component if its constructor removed the owner:
			Entity* pEntity = owner.Get();
			if (pEntity == nullptr)
			{
				World::s_componentRegistry.DestroyComponent(componentEntry);
				return {};
			}

			// Attach component to entity:
			World::s_componentRegistry.AttachComponent(*pEntity, componentEntry, entt::type_name<T>());
			Component& component = *componentEntry.pComponent;
			const ComponentHandle<T> handle(component.m_componentId, component.m_runtimeId);
			World::s_componentRegistry.InitializeComponent(component);
			return handle;
		}
	}
	template<typename T>
	inline ComponentHandle<T> Entity::FindComponent(ComponentId id) const
	{
		static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
		const Component* pComponent = World::s_componentRegistry.Find(id);
		if (pComponent == nullptr || pComponent->m_pEntity != this || typeid(*pComponent) != typeid(T))
			return {};
		return ComponentHandle<T>(id, pComponent->m_runtimeId);
	}
	template<typename T>
	inline void Entity::RemoveComponent(ComponentHandle<T> handle)
	{
		const Component* pComponent = handle.Resolve();
		if (pComponent == nullptr || pComponent == &m_transform || pComponent->m_pEntity != this)
			return;
		World::s_componentRegistry.RemoveComponent(*this, pComponent->m_componentId);
		World::s_componentRegistry.DispatchActivationChanges();
	}
}