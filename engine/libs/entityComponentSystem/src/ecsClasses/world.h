#pragma once
#include "componentHandle.h"
#include "componentId.h"
#include "entityHandle.h"
#include <memory>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <vector>



// Forward declarations:
namespace emberApplication
{
	class Application;
}
namespace emberMath
{
	struct Bounds;
}



namespace emberEcs
{
	// Forward declarations:
	class Camera;
	class Component;
	class ComponentRegistry;
	class CopyOperation;
	class Entity;
	class Transform;



	class World
	{
		// Friends:
		friend class Component;
		friend class ComponentRegistry;
		friend class CopyOperation;
		friend class Entity;
		friend class EntityHandle;
		friend class emberApplication::Application;

	private: // Members:
		static bool s_isInitialized;
		static std::unordered_map<EntityId, std::unique_ptr<Entity>> s_entities;	// owns the live Entity objects that handles resolve to.
		static ComponentRegistry s_componentRegistry;
		static EntityId s_nextEntityId;				// supplies the next stable ID assigned to a new entity.
		static uint64_t s_nextRuntimeId;			// gives reloaded entities a fresh runtime ID so old handles stay invalid even when a saved EntityId is reused.
		static ComponentId s_nextComponentId;		// supplies the next stable ID assigned to a new component.
		static uint64_t s_nextComponentRuntimeId;	// gives reloaded components a fresh runtime ID so old handles stay invalid even when a saved ComponentId is reused.
		static ComponentHandle<Camera> s_activeCamera;

	public: // Methods:
		// Setters:
		static void SetActiveCamera(ComponentHandle<Camera> camera);

		// Getters:
		static ComponentHandle<Camera> GetActiveCamera();
		static emberMath::Bounds GetBounds();
		static emberMath::Bounds GetActiveBounds();

		// Entity management:
		static EntityHandle CreateEntity(const std::string& name, bool isEnabled = true, Entity* pParent = nullptr);
		static EntityHandle FindEntity(EntityId entityId);
		static std::vector<EntityHandle> FindEntities(const std::string& name);
		static std::vector<EntityHandle> GetEntities();
		static std::vector<EntityHandle> GetRootEntities();
		static uint32_t GetEntityCount();
		static void DestroyEntity(EntityId entityId);
		static void DestroyEntityAndReparentChildren(EntityId entityId);

	private: // Methods:
		// Constructor:
		World() = delete;

		// Management:
		static void Init();
		static void Clear();

		// ECS callbacks:
		static void EarlyUpdate();
		static void FixedUpdate();
		static void Update();
		static void LateUpdate();
		static void OnDestroy();

		// Registry:
		static std::unique_ptr<Entity> ConstructEntity(const std::string& name, Transform& transform, bool isEnabled);
		static void AttachEntity(std::unique_ptr<Entity> pEntity, Entity* pParent);
		static Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId);
		static void QueueEntityDestruction(Entity& entity);
		static void QueueSubtreeDestruction(Entity& root);

		// Render bounds:
		static emberMath::Bounds CalculateBounds(bool activeOnly);
	};
}