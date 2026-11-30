#pragma once
#include "componentHandle.h"
#include "componentId.h"
#include "entityHandle.h"
#include <stdint.h>
#include <memory>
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
	class ComponentRegistry;
	class Entity;



	class World
	{
		// Friends:
		friend class ComponentRegistry;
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
		static emberMath::Bounds s_bounds;			// world-space bounds of active mesh renderers with meshes.

	public: // Methods:
		// Setters:
		static void SetActiveCamera(ComponentHandle<Camera> camera);

		// Getters:
		static ComponentHandle<Camera> GetActiveCamera();
		static emberMath::Bounds GetBounds();

		// Entity management:
		static EntityHandle CreateEntity(const std::string& name);
		static EntityHandle FindEntity(EntityId id);
		static std::vector<EntityHandle> FindEntities(const std::string& name);
		static std::vector<EntityHandle> GetEntities();
		static uint32_t GetEntityCount();
		static void DestroyEntity(EntityId id);

	private: // Methods:
		// Constructor:
		World() = delete;

		// Management:
		static void Init();
		static void Clear();

		// ECS callbacks:
		static void Start();
		static void EarlyUpdate();
		static void FixedUpdate();	// ToDo: move fixed update between update and late update.
		static void Update();
		static void LateUpdate();

		// Registry:
		static Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId);	// returns a borrowed pointer only when both IDs match a live entity.

		// Render bounds:
		static void UpdateBounds(); // combines the world-space bounds of active mesh renderers that have a mesh.
	};
}