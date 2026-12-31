#pragma once
#include "componentId.h"
#include "entityId.h"
#include <deque>
#include <entt/entity/fwd.hpp>
#include <entt/meta/fwd.hpp>
#include <memory>
#include <stdint.h>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>



namespace emberEcs
{
	// Forward declarations:
	class Component;
	template<typename T> class ComponentHandle;
	class CopyContext;
	class CopyOperation;
	class Entity;
	class EntityHandle;
	class Scene;
	class World;



	class ComponentRegistry
	{
		// Friends:
		template<typename T> friend class ComponentHandle;
		friend class Component;
		friend class CopyOperation;
		friend class Entity;
		friend class Scene;
		friend class World;

	private: // Structs:
		// Struct stored by the registry. One pool ter Component type T:
		template<typename T> struct ComponentSlot;
		template<typename T> using ComponentPool = entt::storage_type_t<ComponentSlot<T>>;

		// Struct for finding components in the registry:
		struct ComponentEntry
		{
			entt::entity componentKey;							// key into registry to find the component, needed for component destruction.
			Component* pComponent;								// component itself lives inside the registry in the ComponentSlot.
			// These function pointers allow to call T specialized functions on the stored Component instances: 
			void (*pErase)(entt::registry&, entt::entity);							// stores Erase<T> as an untyped function pointer, which makes the destruction path independent of T.
			entt::meta_any (*pGetComponentAsMeta)(Component&);						// stores &GetComponentAsMeta<T>, which allows to construct entt::meta_any wrapper around component type T, without knowing the type info.
			ComponentEntry (ComponentRegistry::*pConstruct)();						// default-constructs a fresh instance of the same type.
		};

		// For tracking which components changed activation state:
		struct ActivationChange
		{
			Component* pComponent;
			bool isActive;
		};

		// Allows temporary handles to the owning entity and its Transform to resolve during OnDestroy(),
		// even after both objects have been removed from live lookup. The temporary handles expire when OnDestroy() returns.
		struct DestructionContext
		{
			Component* pComponent = nullptr;
			Entity* pEntity = nullptr;
			uint64_t entityRuntimeId = 0;
			uint64_t transformRuntimeId = 0;
		};

		using Callback = void (*)(entt::registry&, uint64_t);

	private: // Members:
		std::unique_ptr<entt::registry> m_pRegistry;					// owns one pool per Component type T holding all components as ComponentSlots.
		std::unordered_map<ComponentId, ComponentEntry> m_components;	// allows quick lookup of a components in the registry.
		std::unordered_set<entt::id_type> m_registeredCallbackTypes;	// tracks the component types T whose callbacks are registered.
		std::unordered_set<entt::id_type> m_registeredReflectionTypes;	// prevents double reflection registration.
		std::vector<Callback> m_earlyUpdateCallbacks;					// vector of registered early update callbacks, one entry per component type T.
		std::vector<Callback> m_fixedUpdateCallbacks;					// vector of registered fixed update callbacks, one entry per component type T.
		std::vector<Callback> m_updateCallbacks;						// vector of registered update callbacks, one entry per component type T.
		std::vector<Callback> m_lateUpdateCallbacks;					// vector of registered late update callbacks, one entry per component type T.
		// Increments with each EarlyUpdate/Update/FixedUpdate/LateUpdate.
		// Each component has a m_activationPhase, set in ComponentRegistry::UpdateComponentActiveState().
		// Callbacks of a phase are only invoked for components that carry a missmatching m_activationPhase.
		// This way components activated in phase N only start participating in phase N+1.
		uint64_t m_updatePhase = 0;
		std::deque<ActivationChange> m_activationChanges;				// tracks component activation cahnges for dispatch in DispatchActivationChanges().
		std::deque<ComponentEntry> m_pendingRemovals;					// keeps removed components alive until teardown.
		std::unordered_map<EntityId, std::unique_ptr<Entity>> m_pendingEntities;	// keeps entities alive until their Transform is destroyed.
		DestructionContext m_destructionContext;						// allows access to transform component in OnDestroy().

	private: // Methods:
		// Constructor/Destructor:
		ComponentRegistry();
		~ComponentRegistry();

		// Move assignment: (needed for reinitializing World static ComponentRegistry)
		ComponentRegistry& operator=(ComponentRegistry&& other) noexcept;

		// Lookup:
		static Component* Resolve(ComponentId id, uint64_t runtimeId);
		static entt::meta_any ResolveComponentAsMeta(ComponentId id, uint64_t runtimeId);
		Component* Find(ComponentId id) const;

		// Ownership:
		template<typename T>
		ComponentEntry Construct();
		void AssignIdentity(Component& component, std::string_view name);
		static bool CopyOwnedResources(entt::meta_any& source, entt::meta_any& destination, CopyContext& context);
		static bool CopySerializableProperties(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context);
		Component* AttachComponent(EntityHandle owner, const ComponentEntry& componentEntry);
		void AttachComponent(Entity& entity, const ComponentEntry& componentEntry);
		void RemoveComponent(Entity& entity, ComponentId componentId);
		void RemoveAllComponents(Entity& entity);
		void RemoveComponentAt(std::vector<ComponentId>& componentIds, std::vector<ComponentId>::iterator it);
		void DestroyComponent(const ComponentEntry& componentEntry);
		void DrainDestructionQueue();
		entt::entity CreateComponentKey();

		// Typed function pointers: (these are the functions that get stored in ComponentEntry)
		template<typename T>
		static void Erase(entt::registry& registry, entt::entity componentKey);
		template<typename T>
		static entt::meta_any GetComponentAsMeta(Component& component);

		// Callbacks:
		void InitializeComponent(Component& component);
		void BeginInitialization(Component& component);
		void CompleteInitialization(Component& component);
		void UpdateComponentActiveState(Component& component);			// called by component on active state change.
		void UpdateSubtreeComponentActiveStates(const Entity& entity);	// called by entity on active state change.

		// Callback dispatch:
		void DispatchActivationChanges();
		void Dispatch(const std::vector<Callback>& callbacks);

		// Callback registration:
		template<typename T>
		ComponentPool<T>& Register();
		template<typename T>
		void RegisterReflection(T& component);
		template<typename T>
		void RegisterCallbacks(entt::id_type typeId);
		template<typename T, void (Component::*pCallback)()>
		static void PoolUpdateCallback(entt::registry& registry, uint64_t updatePhase);
	};
}