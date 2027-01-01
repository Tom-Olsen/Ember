#pragma once
#include "activityFilter.h"
#include "componentHandle.h"
#include "componentId.h"
#include "componentRegistry.h"
#include "entityHandle.h"
#include "sceneHandle.h"
#include <memory>
#include <stdint.h>
#include <string>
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
	class CopyOperation;
	class Entity;
	class Scene;



	class World
	{
		// Friends:
		friend class Component;
		friend class ComponentRegistry;
		friend class CopyOperation;
		friend class Entity;
		friend class EntityHandle;
		friend class Scene;
		friend class SceneHandle;
		friend class emberApplication::Application;

	private: // Members:
		static bool s_isInitialized;
		static std::vector<std::unique_ptr<Scene>> s_scenes;	// all loaded scenes in creation order.
		static uint64_t s_nextSceneRuntimeId;					// each scene gets its own id, monotonically increasing with each new scene.
		static ComponentRegistry s_componentRegistry;			// owns the components of all scenes.
		static EntityId s_nextEntityId;							// supplies the next stable ID assigned to a new entity.
		static uint64_t s_nextRuntimeId;						// gives reloaded entities a fresh runtime ID so old handles stay invalid even when a saved EntityId is reused.
		static ComponentId s_nextComponentId;					// supplies the next stable ID assigned to a new component.
		static uint64_t s_nextComponentRuntimeId;				// gives reloaded components a fresh runtime ID so old handles stay invalid even when a saved ComponentId is reused.
		static ComponentHandle<Camera> s_mainCamera;

	public: // Methods:
		// Setters:
		static void SetMainCamera(ComponentHandle<Camera> camera);

		// Getters:
		static ComponentHandle<Camera> GetMainCamera();
		static emberMath::Bounds GetBounds();
		static emberMath::Bounds GetActiveBounds();

		// Scene management:
		static SceneHandle CreateScene(const std::string& name, bool isEnabled = true);
		static void DestroyScene(SceneHandle scene);
		static std::vector<SceneHandle> GetScenes();

		// Entity management:
		static EntityHandle FindEntity(EntityId entityId, ActivityFilter filter = ActivityFilter::all);
		static std::vector<EntityHandle> FindEntities(const std::string& name, ActivityFilter filter = ActivityFilter::all);
		static std::vector<EntityHandle> GetEntities(ActivityFilter filter = ActivityFilter::all);
		static std::vector<EntityHandle> GetRootEntities(ActivityFilter filter = ActivityFilter::all);
		static uint32_t GetEntityCount(ActivityFilter filter = ActivityFilter::all);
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
		static Scene* ResolveScene(uint64_t runtimeId);
		static Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId);

		// Render bounds:
		static emberMath::Bounds CalculateBounds(bool activeOnly);
	};
}