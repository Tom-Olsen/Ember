#pragma once
#include "activityFilter.h"
#include "entityHandle.h"
#include "entityId.h"
#include "sceneHandle.h"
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
	class CopyOperation;
	class Entity;
	class Transform;
	class World;



	// Owns the entities of one scene. Their components live in the registry of World. Created and destroyed by World.
	class Scene
	{
		// Friends:
		friend class CopyOperation;
		friend class Entity;
		friend class SceneHandle;
		friend class World;
		friend struct std::default_delete<Scene>;	// gives default deleter access to private destructor.

	private: // Members:
		uint64_t m_runtimeId;
		std::string m_name;
		bool m_isEnabled;							// a disabled scene acts like a disabled parent of all its root entities.
		bool m_isDestructionQueued = false;
		std::unordered_map<EntityId, std::unique_ptr<Entity>> m_entities;	// owns the live Entity objects that handles resolve to.

	public: // Methods:
		// Non-copyable:
		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;

		// Non-movable:
		Scene(Scene&& other) noexcept = delete;
		Scene& operator=(Scene&& other) noexcept = delete;

		// Setters:
		void SetName(const std::string& name);
		void SetIsEnabled(bool isEnabled);

		// Getters:
		SceneHandle GetHandle() const;
		const std::string& GetName() const;
		bool GetIsEnabled() const;

		// Entity management:
		EntityHandle CreateEntity(const std::string& name, bool isEnabled = true, Entity* pParent = nullptr);
		EntityHandle FindEntity(EntityId entityId, ActivityFilter filter = ActivityFilter::all) const;
		std::vector<EntityHandle> FindEntities(const std::string& name, ActivityFilter filter = ActivityFilter::all) const;
		std::vector<EntityHandle> GetEntities(ActivityFilter filter = ActivityFilter::all) const;
		std::vector<EntityHandle> GetRootEntities(ActivityFilter filter = ActivityFilter::all) const;
		uint32_t GetEntityCount(ActivityFilter filter = ActivityFilter::all) const;

	private: // Methods:
		// Constructor/Destructor:
		Scene(uint64_t runtimeId, const std::string& name, bool isEnabled);
		~Scene();

		// Management:
		void DestroyEntity(EntityId entityId);
		void DestroyEntityAndReparentChildren(EntityId entityId);
		void Destroy();
		void AdoptSubtree(Entity& root);

		// Registry:
		std::unique_ptr<Entity> ConstructEntity(const std::string& name, Transform& transform, bool isEnabled);
		void AttachEntity(std::unique_ptr<Entity> pEntity, Entity* pParent);
		Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId) const;
		void QueueEntityDestruction(Entity& entity);
		void QueueSubtreeDestruction(Entity& root);
	};
}