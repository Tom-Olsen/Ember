#include "world.h"
#include "bounds.h"
#include "camera.h"
#include "component.h"
#include "componentRegistry.inl"
#include "entity.h"
#include "meshRenderer.h"
#include "renderer.h"
#include "transform.h"
#include <stddef.h>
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



	// Public Methods:
	// Setters:
	void World::SetActiveCamera(ComponentHandle<Camera> camera)
	{
		s_activeCamera = camera;
	}



	// Getters:
	ComponentHandle<Camera> World::GetActiveCamera()
	{
		const Camera* pCamera = s_activeCamera.Get();
		return pCamera != nullptr && pCamera->GetIsActive() ? s_activeCamera : ComponentHandle<Camera>();
	}
	emberMath::Bounds World::GetBounds()
	{
		return CalculateBounds(false);
	}
	emberMath::Bounds World::GetActiveBounds()
	{
		return CalculateBounds(true);
	}



	// Entity management:
	EntityHandle World::CreateEntity(const std::string& name, bool isEnabled, Entity* pParent)
	{
		if (!s_isInitialized || (pParent != nullptr && pParent->m_isDestructionQueued))
			return {};

		// Create entity with transform component:
		const ComponentRegistry::ComponentEntry transform = s_componentRegistry.Construct<Transform>();
		std::unique_ptr<Entity> pEntity = ConstructEntity(name, *static_cast<Transform*>(transform.pComponent), isEnabled);
		const EntityHandle handle = pEntity->GetHandle();

		// Attach transform to entity and entity to world and parent (if any):
		s_componentRegistry.AttachComponent(*pEntity, transform);
		AttachEntity(std::move(pEntity), pParent);

		// Iniitilize transform (OnCreate + OnActivate if active):
		s_componentRegistry.InitializeComponent(*transform.pComponent);
		return handle;
	}
	EntityHandle World::FindEntity(EntityId entityId)
	{
		auto it = s_entities.find(entityId);
		return it != s_entities.end() ? it->second->GetHandle() : EntityHandle();
	}
	std::vector<EntityHandle> World::FindEntities(const std::string& name)
	{
		std::vector<EntityHandle> matches;
		for (const auto& [entityId, pEntity] : s_entities)
		{
			if (pEntity->GetName() == name)
				matches.push_back(pEntity->GetHandle());
		}
		return matches;
	}
	std::vector<EntityHandle> World::GetEntities()
	{
		std::vector<EntityHandle> handles;
		handles.reserve(s_entities.size());
		for (const auto& [entityId, pEntity] : s_entities)
			handles.push_back(pEntity->GetHandle());
		return handles;
	}
	std::vector<EntityHandle> World::GetRootEntities()
	{
		std::vector<EntityHandle> roots;
		for (const auto& [entityId, pEntity] : s_entities)
		{
			if (pEntity->m_pParent == nullptr)
				roots.push_back(pEntity->GetHandle());
		}
		return roots;
	}
	uint32_t World::GetEntityCount()
	{
		return static_cast<uint32_t>(s_entities.size());
	}
	void World::DestroyEntity(EntityId entityId)
	{
		// Skip if entityId doesnt exist:
		auto it = s_entities.find(entityId);
		if (it == s_entities.end())
			return;

		// Destroy descendents:
		QueueSubtreeDestruction(*it->second);
		s_componentRegistry.DispatchActivationChanges();
	}
	void World::DestroyEntityAndReparentChildren(EntityId entityId)
	{
		// Skip if entityId doesnt exist:
		auto it = s_entities.find(entityId);
		if (it == s_entities.end())
			return;

		// Destroy entity and reparent its children to entities parent:
		QueueEntityDestruction(*it->second);
		s_componentRegistry.DispatchActivationChanges();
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

		s_isInitialized = false;
		s_activeCamera = {};

		// Destroy all root entities, this ensures correct ordering, descendents first:
		for (EntityHandle root : GetRootEntities())
			QueueSubtreeDestruction(*root.Get());

		s_componentRegistry.DispatchActivationChanges();
		OnDestroy();
	}



	// ECS callbacks:
	void World::EarlyUpdate()
	{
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

		Camera* pCamera = GetActiveCamera().Get();
		if (pCamera != nullptr)
			emberCore::Renderer::SetActiveCamera(pCamera->GetTransform()->GetWorldPosition(), pCamera->GetViewMatrix(), pCamera->GetProjectionMatrix());
	}
	void World::OnDestroy()
	{
		s_componentRegistry.DrainDestructionQueue();
	}



	// Registry:
	std::unique_ptr<Entity> World::ConstructEntity(const std::string& name, Transform& transform, bool isEnabled)
	{
		return std::unique_ptr<Entity>(new Entity(s_nextEntityId++, s_nextRuntimeId++, name, transform, isEnabled));
	}
	void World::AttachEntity(std::unique_ptr<Entity> pEntity, Entity* pParent)
	{
		// Keep the authored local transform when attaching to the parent:
		if (pParent != nullptr)
		{
			pParent->m_children.push_back(pEntity.get());
			pEntity->m_pParent = pParent;
		}
		const EntityId id = pEntity->GetId();
		s_entities.emplace(id, std::move(pEntity));
	}
	Entity* World::ResolveEntity(EntityId entityId, uint64_t runtimeId)
	{
		// Normal access:
		auto it = s_entities.find(entityId);
		if (it != s_entities.end() && it->second->m_runtimeId == runtimeId)
			return it->second.get();

		// Access to temporary Entity* via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = s_componentRegistry.m_destructionContext;
		if (destruction.pEntity != nullptr && destruction.entityRuntimeId == runtimeId && destruction.pEntity->GetId() == entityId)
			return destruction.pEntity;

		// Failed access:
		return nullptr;
	}
	void World::QueueEntityDestruction(Entity& entity)
	{
		// Queue entity for destruction:
		auto it = s_entities.find(entity.GetId());
		s_componentRegistry.m_pendingEntities.emplace(entity.GetId(), std::move(it->second));
		s_entities.erase(it);
		entity.m_isDestructionQueued = true;

		// Remove all components (transform is removed separately):
		s_componentRegistry.RemoveAllComponents(entity);
		s_componentRegistry.RemoveComponent(entity, entity.m_transform.GetId());
		entity.RemoveFromHierarchy();
	}
	void World::QueueSubtreeDestruction(Entity& root)
	{
		// Build descendents subtree, starting with root:
		std::vector<Entity*> subtree{&root};
		for (size_t i = 0; i < subtree.size(); i++)
		{
			const std::vector<Entity*>& children = subtree[i]->m_children;
			subtree.insert(subtree.end(), children.begin(), children.end());
		}

		// Queue destruction in reversed order:
		for (auto it = subtree.rbegin(); it != subtree.rend(); it++)
			QueueEntityDestruction(**it);
	}



	// Render bounds:
	emberMath::Bounds World::CalculateBounds(bool activeOnly)
	{
		emberMath::Bounds bounds;
		bool hasBounds = false;
		for (const auto& [componentId, entry] : s_componentRegistry.m_components)
		{
			// Grab all active meshRenderer components:
			const MeshRenderer* pMeshRenderer = dynamic_cast<const MeshRenderer*>(entry.pComponent);
			if (pMeshRenderer == nullptr || !pMeshRenderer->HasMesh() || (activeOnly && !pMeshRenderer->GetIsActive()))
				continue;

			// Seed the union from the first mesh's bounds:
			if (!hasBounds)
			{
				bounds = pMeshRenderer->GetWorldBounds();
				hasBounds = true;
			}
			else
				bounds.Encapsulate(pMeshRenderer->GetWorldBounds());
		}
		return bounds;
	}
}