#pragma once
#include "componentHandle.h"
#include "entityHandle.h"
#include "sceneHandle.h"
#include <stdint.h>
#include <string>
#include <string_view>



namespace emberEcs
{
	// Forward declarations:
	class Entity;
	class Transform;



	class Component
	{
		// Friends:
		friend class ComponentRegistry;
		friend class Entity;
		friend class Transform;

	private: // Enums:
		enum class InitializationState : uint8_t
		{
			pendingCreation,
			pendingActivation,
			initialized
		};

	private: // Members:
		ComponentId m_componentId;
		uint64_t m_runtimeId;
		std::string m_name;			// class name, set automatically by the engine via type reflection. Not user editable.
		bool m_isEnabled;
		InitializationState m_initializationState = InitializationState::pendingCreation;
		bool m_isActive = false;
		bool m_hasStarted = false;
		bool m_removalQueued;
		uint64_t m_activationPhase = 0;
		Entity* m_pEntity = nullptr;

	public: // Methods:
		// Constructor/Destructor:
		Component();
		virtual ~Component();

		// Non-copyable:
		Component(const Component&) = delete;
		Component& operator=(const Component&) = delete;

		// Non-movable:
		Component(Component&&) = delete;
		Component& operator=(Component&&) = delete;

		// Setters:
		void SetIsEnabled(bool isEnabled);

		// Getters:
		ComponentId GetId() const;
		ComponentHandle<Component> GetHandle() const;
		const std::string& GetName() const;
		std::string_view GetClassName() const;
		bool GetIsEnabled() const;
		virtual bool CanDisable() const;
		bool GetIsActive() const;
		SceneHandle GetScene() const;
		EntityHandle GetEntity() const;
		ComponentHandle<Transform> GetTransform() const;

		// Templated methods:
		template<typename T>
		ComponentHandle<T> GetComponent(uint32_t index = 0) const;

		// Reflection callback:
		virtual void RegisterReflection();

		// Lifecycle callbacks:
		virtual void OnCreate() {};
		virtual void OnActivate() {};
		virtual void OnDeactivate() {};
		virtual void Start() {};

		// Update callbacks:
		virtual void EarlyUpdate() {};
		virtual void Update() {};
		virtual void LateUpdate() {};
		virtual void FixedUpdate() {};

		// Deferred callbacks:
		virtual void OnDestroy() {};
	};
}