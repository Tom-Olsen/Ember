#pragma once
#include "componentRegistry.h"
#include "component.h"
#include <entt/entity/registry.hpp>
#include <optional>
#include <utility>



namespace emberEcs
{
	// The registry holds one pool of ComponentSlots per component type T:
	template<typename T>
	struct ComponentRegistry::ComponentSlot
	{
		static constexpr bool in_place_delete = true;	// read by EnTT at cmopile time to set pools deletion policy. true = removing an entry leaves an empty slot, making component ptrs stable.
		std::optional<T> component;						// allows us to keep a slot reserved with an empty optional, while the T destructor is running. Otherwise EnTT would claim the slot immediatly.
	};



	// Ownership:
	template<typename T, typename... Args>
	inline ComponentRegistry::ComponentEntry ComponentRegistry::Construct(Args&&... args)
	{
		ComponentPool<T>& pool = Register<T>();	// gets existing pool in registry for component type T, or adds new one.
		const entt::entity componentKey = CreateComponentKey();
		// Reserve the slot first so a component constructor can add other components of the same type.
		ComponentSlot<T>& slot = pool.emplace(componentKey);							// reserve a slot.
		T& component = slot.component.emplace(std::forward<Args>(args)...);	// construct new component.
		return {componentKey, &component, &Erase<T>};
	}
	template<typename T>
	inline void ComponentRegistry::Erase(entt::registry& registry, entt::entity componentKey)
	{
		// Destruction of components and freeing registry slot are separated.
		// Otherwise registry could break if destructor calls AddComponent<T>() and tries reusing the slot before destruction is complete.
		ComponentPool<T>& pool = registry.storage<ComponentSlot<T>>();	// grab typed pool.
		pool.get(componentKey).component.reset();					// keep the slot reserved while the destructor runs, including if it adds another T.
		pool.erase(componentKey);									// free the slot.
	}



	// Callbacks:
	template<typename T>
	inline ComponentRegistry::ComponentPool<T>& ComponentRegistry::Register()
	{
		// This method returns an registry pool specialized to the component type T.
		// ComponentRegistry::Construct<T>() adds newly construced components to the designated pool.

		// Get pool for component type T, creates new one if it doesn't exist yet:
		ComponentPool<T>& pool = m_pRegistry->storage<ComponentSlot<T>>();
		const entt::id_type typeId = entt::type_hash<ComponentSlot<T>>::value();

		// Component type T already registered, return existing registry pool:
		if (m_registeredCallbackTypes.contains(typeId))
			return pool;

		// Register the callback methods for this component type T:
		RegisterCallbacks<T>(typeId);
		return pool;
	}
	template<typename T>
	inline void ComponentRegistry::RegisterCallbacks(entt::id_type typeId)
	{
		// Add component type Ts callbacks to callback vectors:
		m_startCallbacks.push_back(&DispatchPool<T, &Component::Start>);
		m_earlyUpdateCallbacks.push_back(&DispatchPool<T, &Component::EarlyUpdate>);
		m_fixedUpdateCallbacks.push_back(&DispatchPool<T, &Component::FixedUpdate>);
		m_updateCallbacks.push_back(&DispatchPool<T, &Component::Update>);
		m_lateUpdateCallbacks.push_back(&DispatchPool<T, &Component::LateUpdate>);
		m_registeredCallbackTypes.insert(typeId);
	}
	template<typename T, void (Component::*pCallback)()>
	inline void ComponentRegistry::DispatchPool(entt::registry& registry, uint64_t runtimeIdOnDispatch)
	{
		// Get registry pool for component type T:
		ComponentPool<T>& pool = registry.storage<ComponentSlot<T>>();
		const auto end = pool.end();

		// Iterate over all instances (key+component share same index) in the pool:
		for (auto slotIt = pool.begin(); slotIt != end; slotIt++)
		{
			// Check the key before accessing the slot. An erased slot has no payload:
			const entt::entity componentKey = pool.data()[slotIt.index()];
			if (componentKey == entt::tombstone || !slotIt->component.has_value())
				continue;

			// Only components participate that:
			// - not queued for removal (!base.m_removalQueued)
			// - valid runtimeId (base.m_runtimeId != 0)
			// - component was created before this dipatch (runtimeID < runtimeIdOnDispatch)
			// - component is active (base.GetIsActive())
			T& component = *slotIt->component;
			const Component& base = component;
			if (!base.m_removalQueued && base.m_runtimeId != 0 && base.m_runtimeId < runtimeIdOnDispatch && base.GetIsActive())
				(component.*pCallback)();
		}
	}
}