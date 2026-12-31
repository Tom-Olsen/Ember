#pragma once
#include "componentHandle.h"
#include "componentId.h"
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
	class ComponentRegistry;
	class CopyOperation;
	class Entity;
	class Scene;



	class World
	{
		// Friends:
		friend class ComponentRegistry;
		friend class CopyOperation;
		friend class EntityHandle;
		friend class Scene;
		friend class SceneHandle;
		friend class emberApplication::Application;

	private: // Members:
		static bool s_isInitialized;
		static std::vector<std::unique_ptr<Scene>> s_scenes;	// all loaded scenes in creation order.
		static uint64_t s_nextSceneRuntimeId;					// each scene gets its own id, monotonically increasing with each new scene.
		// Increments with each EarlyUpdate/Update/FixedUpdate/LateUpdate, shared by all scenes.
		// Each component has a m_activationPhase, set in ComponentRegistry::UpdateComponentActiveState().
		// Callbacks of a phase are only invoked for components that carry a missmatching m_activationPhase.
		// This way components activated in phase N only start participating in phase N+1.
		static uint64_t s_updatePhase;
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
		static SceneHandle CreateScene(const std::string& name);
		static void DestroyScene(SceneHandle scene);
		static std::vector<SceneHandle> GetScenes();

		// Entity management:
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
		static void Dispatch(void (Scene::*pCallback)());

		// Registry:
		static Scene* ResolveScene(uint64_t runtimeId);
		static Entity* ResolveEntity(EntityId entityId, uint64_t runtimeId);

		// Render bounds:
		static emberMath::Bounds CalculateBounds(bool activeOnly);
	};
}