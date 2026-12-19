#pragma once
#include "componentRegistry.h"
#include "component.h"
#include "reflection.h"
#include <entt/entity/registry.hpp>
#include <entt/meta/meta.hpp>
#include <optional>
#include <type_traits>	// TMP: Remove with the copy constructor fallback.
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
		ComponentSlot<T>& slot = pool.emplace(componentKey);				// reserve a slot.
		T& component = slot.component.emplace(std::forward<Args>(args)...);	// construct new component.
		RegisterReflection(component);										// register component reflection.
		return {componentKey, &component, &Erase<T>, &GetComponentAsMeta<T>, &ConstructCopy<T>};
	}



	// Typed function pointers:
	template<typename T>
	inline void ComponentRegistry::Erase(entt::registry& registry, entt::entity componentKey)
	{
		// Destruction of components and freeing registry slot are separated.
		// Otherwise registry could break if destructor calls AddComponent<T>() and tries reusing the slot before destruction is complete.
		ComponentPool<T>& pool = registry.storage<ComponentSlot<T>>();	// grab typed pool.
		pool.get(componentKey).component.reset();					// keep the slot reserved while the destructor runs, including if it adds another T.
		pool.erase(componentKey);									// free the slot.
	}
	template<typename T>
	inline entt::meta_any ComponentRegistry::GetComponentAsMeta(Component& component)
	{
		return entt::forward_as_meta(dynamic_cast<T&>(component));
	}
	template<typename T>
	inline ComponentRegistry::ComponentEntry ComponentRegistry::ConstructCopy(ComponentRegistry& registry, const Component& source)
	{
		const T& typedSource = dynamic_cast<const T&>(source);

		if constexpr (std::is_same_v<T, Camera>)	// TMP: Remove once all components use reflection for copying.
		{
			const ComponentEntry copy = registry.Construct<T>();
			entt::meta_any destination = GetComponentAsMeta<T>(*copy.pComponent);
			if (!CopySerializableProperties(entt::forward_as_meta(typedSource), destination))
			{
				registry.DestroyComponent(copy);
				return {};
			}
			return copy;
		}
		else	// TMP: Remove this fallback after the last component migrates.
		{
			static_assert(std::is_copy_constructible_v<T>, "Components copied by constructor must have an accessible copy constructor.");	// TMP: Remove with the fallback.
			return registry.Construct<T>(typedSource);	// TMP: Remove with the fallback.
		}
	}



	// Callback registration:
	template<typename T>
	inline void ComponentRegistry::RegisterReflection(T& component)
	{
		const entt::id_type typeId = entt::type_id<T>().hash();
		if (!m_registeredReflectionTypes.insert(typeId).second || Reflection::IsRegistered<T>())
			return;

		// Call through Component so virtual dispatch can reach even a private override.
		Component& base = component;
		base.RegisterReflection();
	}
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
		m_earlyUpdateCallbacks.push_back(&PoolUpdateCallback<T, &Component::EarlyUpdate>);
		m_fixedUpdateCallbacks.push_back(&PoolUpdateCallback<T, &Component::FixedUpdate>);
		m_updateCallbacks.push_back(&PoolUpdateCallback<T, &Component::Update>);
		m_lateUpdateCallbacks.push_back(&PoolUpdateCallback<T, &Component::LateUpdate>);
		m_registeredCallbackTypes.insert(typeId);
	}
	template<typename T, void (Component::*pCallback)()>
	inline void ComponentRegistry::PoolUpdateCallback(entt::registry& registry, uint64_t updatePhase)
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

			// Component activated in this phase do not participate yet:
			Component& component = *slotIt->component;
			if (!component.m_isActive || component.m_activationPhase == updatePhase)
				continue;

			// Components first update phase contribution, call Start():
			if (!component.m_hasStarted)
			{
				component.m_hasStarted = true;
				component.Start();
				// Start may disable, remove, or reactivate the component.
				if (!component.m_isActive || component.m_activationPhase == updatePhase)
					continue;
			}

			// Invoke callback:
			(component.*pCallback)();
		}
	}
}