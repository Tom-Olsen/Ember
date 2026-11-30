#include "world.h"
#include "bounds.h"
#include "camera.h"
#include "component.h"
#include "componentRegistry.inl"
#include "entity.h"
#include "meshRenderer.h"
#include "transform.h"
#include <entt/core/type_info.hpp>
#include <utility>



namespace emberEcs
{
	// Static members:
	bool World::s_isInitialized = false;
	std::unordered_map<EntityId, std::unique_ptr<Entity>> World::s_entities;
	ComponentRegistry World::s_componentRegistry;
	EntityId World::s_nextEntityId = 1;
	uint64_t World::s_nextRuntimeId = 1;
	ComponentId World::s_nextComponentId = 1;
	uint64_t World::s_nextComponentRuntimeId = 1;
	ComponentHandle<Camera> World::s_activeCamera;
	emberMath::Bounds World::s_bounds;



	// Public Methods:
	// Setters:
	void World::SetActiveCamera(ComponentHandle<Camera> camera)
	{
		s_activeCamera = camera;
	}



	// Getters:
	ComponentHandle<Camera> World::GetActiveCamera()
	{
		const Camera* camera = s_activeCamera.Get();
		return camera != nullptr && camera->GetIsActive() ? s_activeCamera : ComponentHandle<Camera>();
	}
	emberMath::Bounds World::GetBounds()
	{
		return s_bounds;
	}



	// Entity management:
	EntityHandle World::CreateEntity(const std::string& name)
	{
		if (!s_isInitialized)
			return {};

		// Get and update entity/runtime Id:
		const EntityId entityId = s_nextEntityId++;
		const uint64_t runtimeId = s_nextRuntimeId++;

		// Create component with transform:
		const ComponentRegistry::ComponentEntry transform = s_componentRegistry.Construct<Transform>();
		std::unique_ptr<Entity> entity = std::unique_ptr<Entity>(new Entity(entityId, runtimeId, name, *static_cast<Transform*>(transform.component)));

		// Add entity and component to registry:
		auto it = s_entities.emplace(entityId, std::move(entity)).first;
		s_componentRegistry.AttachComponent(*it->second, transform, entt::type_name<Transform>());
		return it->second->GetHandle();
	}
	EntityHandle World::FindEntity(EntityId id)
	{
		auto it = s_entities.find(id);
		return it != s_entities.end() ? it->second->GetHandle() : EntityHandle();
	}
	std::vector<EntityHandle> World::FindEntities(const std::string& name)
	{
		std::vector<EntityHandle> matches;
		for (const auto& [id, entity] : s_entities)
		{
			if (entity->GetName() == name)
				matches.push_back(entity->GetHandle());
		}
		return matches;
	}
	std::vector<EntityHandle> World::GetEntities()
	{
		std::vector<EntityHandle> handles;
		handles.reserve(s_entities.size());
		for (const auto& [id, entity] : s_entities)
			handles.push_back(entity->GetHandle());
		return handles;
	}
	uint32_t World::GetEntityCount()
	{
		return static_cast<uint32_t>(s_entities.size());
	}
	void World::DestroyEntity(EntityId id)
	{
		auto it = s_entities.find(id);
		if (it == s_entities.end())
			return;

		// Invalidate handles while keeping the Entity object alive through component teardown:
		auto entity = std::move(it->second);
		s_entities.erase(it);
		s_componentRegistry.RemoveAllComponents(*entity);
		s_componentRegistry.RemoveComponent(*entity, entity->m_transform.GetId());

		// If dispatching, defer entity destruction:
		if (s_componentRegistry.m_isDispatching)
			s_componentRegistry.m_pendingEntities.push_back(std::move(entity));
	}



	// Private Methods:
	// Management:
	void World::Init()
	{
		if (s_isInitialized)
			return;

		s_componentRegistry = ComponentRegistry();
		s_isInitialized = true;
	}
	void World::Clear()
	{
		if (!s_isInitialized)
			return;

		s_activeCamera = {};
		while (!s_entities.empty())
			DestroyEntity(s_entities.begin()->first);
		s_bounds = emberMath::Bounds();
		s_isInitialized = false;
	}



	// ECS callbacks:
	void World::Start()
	{
		s_componentRegistry.Dispatch(s_componentRegistry.m_startCallbacks);
	}
	void World::EarlyUpdate()
	{
		UpdateBounds();
		s_componentRegistry.Dispatch(s_componentRegistry.m_earlyUpdateCallbacks);
	}
	void World::FixedUpdate()
	{
		s_componentRegistry.Dispatch(s_componentRegistry.m_fixedUpdateCallbacks);
	}
	void World::Update()
	{
		s_componentRegistry.Dispatch(s_componentRegistry.m_updateCallbacks);
	}
	void World::LateUpdate()
	{
		s_componentRegistry.Dispatch(s_componentRegistry.m_lateUpdateCallbacks);
	}



	// Registry:
	Entity* World::ResolveEntity(EntityId entityId, uint64_t runtimeId)
	{
		auto it = s_entities.find(entityId);
		return it != s_entities.end() && it->second->m_runtimeId == runtimeId ? it->second.get() : nullptr;
	}



	// Render bounds:
	void World::UpdateBounds()
	{
		bool hasBounds = false;
		for (const auto& [id, entry] : s_componentRegistry.m_components)
		{
			// Grab all active meshRenderer components:
			MeshRenderer* meshRenderer = dynamic_cast<MeshRenderer*>(entry.component);
			if (meshRenderer == nullptr || !meshRenderer->GetIsActive() || !meshRenderer->HasMesh())
				continue;

			// Seed the union from the first mesh's bounds:
			if (!hasBounds)
			{
				s_bounds = meshRenderer->GetWorldBounds();
				hasBounds = true;
			}
			else
				s_bounds.Encapsulate(meshRenderer->GetWorldBounds());
		}
		if (!hasBounds)
			s_bounds = emberMath::Bounds();
	}
}