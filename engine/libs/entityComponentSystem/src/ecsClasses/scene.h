#pragma once
#include "componentRegistry.h"
#include "entityHandle.h"
#include "entityId.h"
#include <memory>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <vector>



// Forward declarations:
namespace emberMath
{
	struct Bounds;
}



namespace emberEcs
{
	// Forward declarations:
	class Component;
	class CopyOperation;
	class Entity;
	class Transform;
	class World;



	// Owns the entities of one scene together with their components.
	class Scene
	{
		// Friends:
		friend class Component;
		friend class ComponentRegistry;
		friend class CopyOperation;
		friend class Entity;
		friend class World;
		friend struct std::default_delete<Scene>;	// gives default deleter access to private destructor.

	private: // Members:
		std::unordered_map<EntityId, std::unique_ptr<Entity>> m_entities;	// owns the live Entity objects that handles resolve to.
		ComponentRegistry m_componentRegistry;	// declared after m_entities, so components are destroyed before their entities.

	public: // Methods:
		// Non-copyable:
		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;

		// Non-movable:
		Scene(Scene&& other) noexcept = delete;
		Scene& operator=(Scene&& other) noexcept = delete;

	private: // Methods:
		// Constructor/Destructor:
		Scene();
		~Scene();

		// Entity management:
		EntityHandle CreateEntity(const std::string& name, bool isEnabled, Entity* pParent);
		EntityHandle FindEntity(EntityId entityId) const;
		std::vector<EntityHandle> FindEntities(const std::string& name) const;
		std::vector<EntityHandle> GetEntities() const;
		std::vector<EntityHandle> GetRootEntities() const;
		uint32_t GetEntityCount() const;
		void DestroyEntity(EntityId entityId);
		void DestroyEntityAndReparentChildren(EntityId entityId);
		void Clear();

		// ECS callbacks:
		void EarlyUpdate();
		void FixedUpdate();
		void Update();
		void LateUpdate();
		void OnDestroy();

		// Registry:
		std::unique_ptr<Entity> ConstructEntity(const std::string& name, Transform& transform, bool isEnabled);
		void AttachEntity(std::unique_ptr<Entity> pEntity, Entity* pParent);
		Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId) const;
		void QueueEntityDestruction(Entity& entity);
		void QueueSubtreeDestruction(Entity& root);

		// Render bounds:
		emberMath::Bounds CalculateBounds(bool activeOnly) const;
	};
}