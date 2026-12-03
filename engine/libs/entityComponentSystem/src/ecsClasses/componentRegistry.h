#pragma once
#include "componentId.h"
#include <entt/entity/fwd.hpp>
#include <stddef.h>
#include <stdint.h>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>



namespace emberEcs
{
	// Forward declarations:
	class Component;
	template<typename T> class ComponentHandle;
	class Entity;
	class World;



	class ComponentRegistry
	{
		// Friends:
		template<typename T> friend class ComponentHandle;
		friend class Entity;
		friend class World;

	private: // Structs:
		// Struct stored by the registry. One pool ter Component type T:
		template<typename T> struct ComponentSlot;

		template<typename T>
		using ComponentPool = entt::storage_type_t<ComponentSlot<T>>;

		// Struct for finding components in the registry:
		struct ComponentEntry
		{
			entt::entity componentKey;						// key into registry to find the component, needed for component destruction.
			Component* pComponent;							// component itself lives inside the registry in the ComponentSlot.
			void (*pErase)(entt::registry&, entt::entity);	// stores Erase<T> as an untyped function pointer, which makes the destruction path independent of T.
		};

		// Function pointer naming:
		using Callback = void (*)(entt::registry&, uint64_t);

	private: // Members:
		std::unique_ptr<entt::registry> m_pRegistry;						// owns one pool per Component type T holding all components as ComponentSlots.
		std::unordered_map<ComponentId, ComponentEntry> m_components;	// allows quick lookup of a components in the registry.
		std::unordered_set<entt::id_type> m_registeredCallbackTypes;	// tracks the component types T whose callbacks are registered.
		std::vector<Callback> m_startCallbacks;							// vector of registered start callbacks, one entry per component type T.
		std::vector<Callback> m_earlyUpdateCallbacks;					// vector of registered early update callbacks, one entry per component type T.
		std::vector<Callback> m_fixedUpdateCallbacks;					// vector of registered fixed update callbacks, one entry per component type T.
		std::vector<Callback> m_updateCallbacks;						// vector of registered update callbacks, one entry per component type T.
		std::vector<Callback> m_lateUpdateCallbacks;					// vector of registered late update callbacks, one entry per component type T.
		std::vector<ComponentEntry> m_pendingRemovals;					// components waiting for destruction at the end of the frame.
		std::vector<std::unique_ptr<Entity>> m_pendingEntities;			// keeps entities alive until their queued components are destroyed.
		bool m_isDispatching = false;

	private: // Methods:
		// Constructor/Destructor:
		ComponentRegistry();
		~ComponentRegistry();

		// Move assignment: (needed for reinitializing World static ComponentRegistry)
		ComponentRegistry& operator=(ComponentRegistry&& other) noexcept;

		// Lookup:
		static Component* Resolve(ComponentId id, uint64_t runtimeId);
		Component* Find(ComponentId id) const;

		// Ownership:
		template<typename T, typename... Args>
		ComponentEntry Construct(Args&&... args);
		void AttachComponent(Entity& entity, const ComponentEntry& componentEntry, std::string_view name);
		void RemoveComponent(Entity& entity, ComponentId componentId);
		void RemoveAllComponents(Entity& entity);
		void RemoveComponentAt(std::vector<ComponentId>& componentIds, std::vector<ComponentId>::iterator it);
		void DestroyComponent(const ComponentEntry& componentEntry);
		template<typename T>
		static void Erase(entt::registry& registry, entt::entity componentKey);
		entt::entity CreateComponentKey();

		// Callbacks:
		void Dispatch(const std::vector<Callback>& callbacks);
		template<typename T>
		ComponentPool<T>& Register();
		template<typename T>
		void RegisterCallbacks(entt::id_type typeId);
		template<typename T, void (Component::*pCallback)()>
		static void DispatchPool(entt::registry& registry, uint64_t runtimeIdOnDispatch);
	};
}