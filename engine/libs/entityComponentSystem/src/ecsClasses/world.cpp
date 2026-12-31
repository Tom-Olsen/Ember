#include "world.h"
#include "bounds.h"
#include "camera.h"
#include "entity.h"
#include "renderer.h"
#include "scene.h"
#include "transform.h"



namespace emberEcs
{
	// Static members:
	bool World::s_isInitialized = false;
	std::unique_ptr<Scene> World::s_pScene = std::unique_ptr<Scene>(new Scene());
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
		return s_pScene->CalculateBounds(false);
	}
	emberMath::Bounds World::GetActiveBounds()
	{
		return s_pScene->CalculateBounds(true);
	}



	// Entity management:
	EntityHandle World::CreateEntity(const std::string& name, bool isEnabled, Entity* pParent)
	{
		return s_isInitialized ? s_pScene->CreateEntity(name, isEnabled, pParent) : EntityHandle();
	}
	EntityHandle World::FindEntity(EntityId entityId)
	{
		return s_pScene->FindEntity(entityId);
	}
	std::vector<EntityHandle> World::FindEntities(const std::string& name)
	{
		return s_pScene->FindEntities(name);
	}
	std::vector<EntityHandle> World::GetEntities()
	{
		return s_pScene->GetEntities();
	}
	std::vector<EntityHandle> World::GetRootEntities()
	{
		return s_pScene->GetRootEntities();
	}
	uint32_t World::GetEntityCount()
	{
		return s_pScene->GetEntityCount();
	}
	void World::DestroyEntity(EntityId entityId)
	{
		s_pScene->DestroyEntity(entityId);
	}
	void World::DestroyEntityAndReparentChildren(EntityId entityId)
	{
		s_pScene->DestroyEntityAndReparentChildren(entityId);
	}



	// Private Methods:
	// Management:
	void World::Init()
	{
		if (s_isInitialized)
			return;

		s_pScene = std::unique_ptr<Scene>(new Scene());
		s_isInitialized = true;
	}
	void World::Clear()
	{
		if (!s_isInitialized)
			return;

		s_isInitialized = false;
		s_mainCamera = {};
		s_pScene->Clear();
	}



	// ECS callbacks:
	void World::EarlyUpdate()
	{
		s_pScene->EarlyUpdate();
	}
	void World::FixedUpdate()
	{
		s_pScene->FixedUpdate();
	}
	void World::Update()
	{
		s_pScene->Update();
	}
	void World::LateUpdate()
	{
		s_pScene->LateUpdate();

		// should be moved to PreRender once it exists?
		Camera* pCamera = GetMainCamera().Get();
		if (pCamera != nullptr)
			emberCore::Renderer::SetActiveCamera(pCamera->GetTransform()->GetWorldPosition(), pCamera->GetViewMatrix(), pCamera->GetProjectionMatrix());
	}
	void World::OnDestroy()
	{
		s_pScene->OnDestroy();
	}



	// Registry:
	Entity* World::ResolveEntity(EntityId entityId, uint64_t runtimeId)
	{
		return s_pScene->ResolveEntity(entityId, runtimeId);
	}
}