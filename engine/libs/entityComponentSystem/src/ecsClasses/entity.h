#pragma once
#include "componentHandle.h"
#include "entityId.h"
#include <stdint.h>
#include <memory>
#include <string>
#include <vector>



namespace emberEcs
{
	// Forward declarations:
	class ComponentRegistry;
	class EntityHandle;
	class Transform;
	class World;



	class Entity
	{
		// Friends:
		friend class ComponentRegistry;
		friend class World;
		friend struct std::default_delete<Entity>;	// gives default deleter access to private destructor.

	private: // Members:
		EntityId m_entityId;
		uint64_t m_runtimeId;
		std::string m_name;
		bool m_isEnabled;
		Transform& m_transform;
		std::vector<ComponentId> m_componentIds;	// ids of all attached components in order of attachement.

	public: // Methods:
		// Non-copyable:
		Entity(const Entity&) = delete;
		Entity& operator=(const Entity&) = delete;

		// Non-movable:
		Entity(Entity&& other) noexcept = delete;
		Entity& operator=(Entity&& other) noexcept = delete;

		// Setters:
		void SetName(const std::string& name);
		void SetIsEnabled(bool isEnabled);

		// Getters:
		EntityId GetId() const;
		EntityHandle GetHandle() const;
		const std::string& GetName() const;
		bool GetIsEnabled() const;
		bool GetIsActive() const;
		ComponentHandle<Transform> GetTransform() const;

		// Entity management:
		void Destroy();

		// Components:
		template<typename T>
		bool HasComponent() const;
		template<typename T>
		ComponentHandle<T> GetComponent(uint32_t index = 0) const;
		template<typename T>
		std::vector<ComponentHandle<T>> GetComponents() const;
		template<typename T, typename... Args>
		ComponentHandle<T> AddComponent(Args&&... args);
		template<typename T>
		ComponentHandle<T> FindComponent(ComponentId id) const;
		template<typename T>
		void RemoveComponent(ComponentHandle<T> handle);

	private: // Methods:
		// Constructor/Destructor:
		Entity(EntityId entityId, uint64_t runtimeId, const std::string& name, Transform& transform);
		~Entity();
	};
}