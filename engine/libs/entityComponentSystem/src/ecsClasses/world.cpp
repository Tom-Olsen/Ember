#include "world.h"
#include "bounds.h"
#include "camera.h"
#include "entity.h"
#include "renderer.h"
#include "scene.h"
#include "transform.h"
#include <stddef.h>



namespace emberEcs
{
	// Static members:
	bool World::s_isInitialized = false;
	std::vector<std::unique_ptr<Scene>> World::s_scenes;
	uint64_t World::s_nextSceneRuntimeId = 1;
	uint64_t World::s_updatePhase = 0;
	EntityId World::s_nextEntityId = 1;
	uint64_t World::s_nextRuntimeId = 1;
	ComponentId World::s_nextComponentId = 1;
	uint64_t World::s_nextComponentRuntimeId = 1;
	ComponentHandle<Camera> World::s_mainCamera;



	// Public Methods:
	// Setters:
	void World::SetMainCamera(ComponentHandle<Camera> camera)
	{
		s_mainCamera = camera;
	}



	// Getters:
	ComponentHandle<Camera> World::GetMainCamera()
	{
		const Camera* pCamera = s_mainCamera.Get();
		return pCamera != nullptr && pCamera->GetIsActive() ? s_mainCamera : ComponentHandle<Camera>();
	}
	emberMath::Bounds World::GetBounds()
	{
		return CalculateBounds(false);
	}
	emberMath::Bounds World::GetActiveBounds()
	{
		return CalculateBounds(true);
	}



	// Scene management:
	SceneHandle World::CreateScene(const std::string& name)
	{
		if (!s_isInitialized)
			return {};

		s_scenes.push_back(std::unique_ptr<Scene>(new Scene(s_nextSceneRuntimeId++, name)));
		return s_scenes.back()->GetHandle();
	}
	void World::DestroyScene(SceneHandle scene)
	{
		if (Scene* pScene = scene.Get())
			pScene->Destroy();
	}
	std::vector<SceneHandle> World::GetScenes()
	{
		std::vector<SceneHandle> handles;
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			if (!pScene->m_isDestructionQueued)
				handles.push_back(pScene->GetHandle());
		}
		return handles;
	}



	// Entity management:
	EntityHandle World::FindEntity(EntityId entityId)
	{
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			const EntityHandle handle = pScene->FindEntity(entityId);
			if (handle != EntityHandle())
				return handle;
		}
		return {};
	}
	std::vector<EntityHandle> World::FindEntities(const std::string& name)
	{
		std::vector<EntityHandle> matches;
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			const std::vector<EntityHandle> sceneMatches = pScene->FindEntities(name);
			matches.insert(matches.end(), sceneMatches.begin(), sceneMatches.end());
		}
		return matches;
	}
	std::vector<EntityHandle> World::GetEntities()
	{
		std::vector<EntityHandle> handles;
		handles.reserve(GetEntityCount());
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			const std::vector<EntityHandle> sceneHandles = pScene->GetEntities();
			handles.insert(handles.end(), sceneHandles.begin(), sceneHandles.end());
		}
		return handles;
	}
	std::vector<EntityHandle> World::GetRootEntities()
	{
		std::vector<EntityHandle> roots;
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			const std::vector<EntityHandle> sceneRoots = pScene->GetRootEntities();
			roots.insert(roots.end(), sceneRoots.begin(), sceneRoots.end());
		}
		return roots;
	}
	uint32_t World::GetEntityCount()
	{
		uint32_t count = 0;
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
			count += pScene->GetEntityCount();
		return count;
	}
	void World::DestroyEntity(EntityId entityId)
	{
		// Callbacks can create scenes, so stop iterating before destroying:
		for (size_t i = 0; i < s_scenes.size(); i++)
		{
			if (s_scenes[i]->m_entities.contains(entityId))
			{
				s_scenes[i]->DestroyEntity(entityId);
				return;
			}
		}
	}
	void World::DestroyEntityAndReparentChildren(EntityId entityId)
	{
		// Callbacks can create scenes, so stop iterating before destroying:
		for (size_t i = 0; i < s_scenes.size(); i++)
		{
			if (s_scenes[i]->m_entities.contains(entityId))
			{
				s_scenes[i]->DestroyEntityAndReparentChildren(entityId);
				return;
			}
		}
	}



	// Private Methods:
	// Management:
	void World::Init()
	{
		if (s_isInitialized)
			return;

		s_isInitialized = true;
	}
	void World::Clear()
	{
		if (!s_isInitialized)
			return;

		s_isInitialized = false;
		s_mainCamera = {};

		// Index loop, callbacks can't create scenes anymore but can destroy them:
		for (size_t i = 0; i < s_scenes.size(); i++)
		{
			if (!s_scenes[i]->m_isDestructionQueued)
				s_scenes[i]->Destroy();
		}
		OnDestroy();
	}



	// ECS callbacks:
	void World::EarlyUpdate()
	{
		Dispatch(&Scene::EarlyUpdate);
	}
	void World::FixedUpdate()
	{
		Dispatch(&Scene::FixedUpdate);
	}
	void World::Update()
	{
		Dispatch(&Scene::Update);
	}
	void World::LateUpdate()
	{
		Dispatch(&Scene::LateUpdate);

		// should be moved to PreRender once it exists?
		Camera* pCamera = GetMainCamera().Get();
		if (pCamera != nullptr)
			emberCore::Renderer::SetActiveCamera(pCamera->GetTransform()->GetWorldPosition(), pCamera->GetViewMatrix(), pCamera->GetProjectionMatrix());
	}
	void World::OnDestroy()
	{
		// OnDestroy() callbacks can queue further destructions in scenes that are already drained.
		// This means we have to visit all scenes again if any scene had something queued for destruction:
		bool isDrained = false;
		while (!isDrained)
		{
			isDrained = true;
			for (size_t i = 0; i < s_scenes.size(); i++)
			{
				if (!s_scenes[i]->m_componentRegistry.m_pendingRemovals.empty())
				{
					s_scenes[i]->OnDestroy();
					isDrained = false;
				}
			}
		}

		// Nothing references destroyed scenes anymore, so we can release it:
		std::erase_if(s_scenes, [](const std::unique_ptr<Scene>& pScene) { return pScene->m_isDestructionQueued; });
	}
	void World::Dispatch(void (Scene::*pCallback)())
	{
		s_updatePhase++;

		// Scenes created by a callback only participate from the next phase on:
		const size_t sceneCount = s_scenes.size();
		for (size_t i = 0; i < sceneCount; i++)
			(s_scenes[i].get()->*pCallback)();
	}



	// Registry:
	Scene* World::ResolveScene(uint64_t runtimeId)
	{
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			if (pScene->m_runtimeId == runtimeId)
				return pScene->m_isDestructionQueued ? nullptr : pScene.get();
		}
		return nullptr;
	}
	Entity* World::ResolveEntity(EntityId entityId, uint64_t runtimeId)
	{
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
		{
			if (Entity* pEntity = pScene->ResolveEntity(entityId, runtimeId))
				return pEntity;
		}
		return nullptr;
	}



	// Render bounds:
	emberMath::Bounds World::CalculateBounds(bool activeOnly)
	{
		emberMath::Bounds bounds;
		bool hasBounds = false;
		for (const std::unique_ptr<Scene>& pScene : s_scenes)
			pScene->EncapsulateBounds(activeOnly, bounds, hasBounds);
		return bounds;
	}
}