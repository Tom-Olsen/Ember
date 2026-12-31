#include "scene.h"
#include "bounds.h"
#include "component.h"
#include "componentRegistry.inl"
#include "entity.h"
#include "meshRenderer.h"
#include "transform.h"
#include "world.h"
#include <stddef.h>
#include <utility>



namespace emberEcs
{
	// Public Methods:
	// Setters:
	void Scene::SetName(const std::string& name)
	{
		m_name = name;
	}



	// Getters:
	SceneHandle Scene::GetHandle() const
	{
		return SceneHandle(m_runtimeId);
	}
	const std::string& Scene::GetName() const
	{
		return m_name;
	}



	// Entity management:
	EntityHandle Scene::CreateEntity(const std::string& name, bool isEnabled, Entity* pParent)
	{
		// The parent picks the scene:
		if (pParent != nullptr && &pParent->m_scene != this)
			return pParent->m_scene.CreateEntity(name, isEnabled, pParent);

		if (!World::s_isInitialized || m_isDestructionQueued || (pParent != nullptr && pParent->m_isDestructionQueued))
			return {};

		// Create entity with transform component:
		const ComponentRegistry::ComponentEntry transform = m_componentRegistry.Construct<Transform>();
		std::unique_ptr<Entity> pEntity = ConstructEntity(name, *static_cast<Transform*>(transform.pComponent), isEnabled);
		const EntityHandle handle = pEntity->GetHandle();

		// Attach transform to entity and entity to scene and parent (if any):
		m_componentRegistry.AttachComponent(*pEntity, transform);
		AttachEntity(std::move(pEntity), pParent);

		// Iniitilize transform (OnCreate + OnActivate if active):
		m_componentRegistry.InitializeComponent(*transform.pComponent);
		return handle;
	}
	EntityHandle Scene::FindEntity(EntityId entityId) const
	{
		auto it = m_entities.find(entityId);
		return it != m_entities.end() ? it->second->GetHandle() : EntityHandle();
	}
	std::vector<EntityHandle> Scene::FindEntities(const std::string& name) const
	{
		std::vector<EntityHandle> matches;
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->GetName() == name)
				matches.push_back(pEntity->GetHandle());
		}
		return matches;
	}
	std::vector<EntityHandle> Scene::GetEntities() const
	{
		std::vector<EntityHandle> handles;
		handles.reserve(m_entities.size());
		for (const auto& [entityId, pEntity] : m_entities)
			handles.push_back(pEntity->GetHandle());
		return handles;
	}
	std::vector<EntityHandle> Scene::GetRootEntities() const
	{
		std::vector<EntityHandle> roots;
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->m_pParent == nullptr)
				roots.push_back(pEntity->GetHandle());
		}
		return roots;
	}
	uint32_t Scene::GetEntityCount() const
	{
		return static_cast<uint32_t>(m_entities.size());
	}



	// Private Methods:
	// Constructor/Destructor:
	Scene::Scene(uint64_t runtimeId, const std::string& name)
		: m_runtimeId(runtimeId)
		, m_name(name)
	{

	}
	Scene::~Scene() = default;



	// Management:
	void Scene::DestroyEntity(EntityId entityId)
	{
		// Skip if entityId doesnt exist:
		auto it = m_entities.find(entityId);
		if (it == m_entities.end())
			return;

		// Destroy descendents:
		QueueSubtreeDestruction(*it->second);
		m_componentRegistry.DispatchActivationChanges();
	}
	void Scene::DestroyEntityAndReparentChildren(EntityId entityId)
	{
		// Skip if entityId doesnt exist:
		auto it = m_entities.find(entityId);
		if (it == m_entities.end())
			return;

		// Destroy entity and reparent its children to entities parent:
		QueueEntityDestruction(*it->second);
		m_componentRegistry.DispatchActivationChanges();
	}
	void Scene::Destroy()
	{
		// Flag first, so callbacks can't destroy the scene again or add entities to it:
		m_isDestructionQueued = true;

		// Destroy all root entities, this ensures correct ordering, descendents first:
		for (EntityHandle root : GetRootEntities())
			QueueSubtreeDestruction(*root.Get());

		m_componentRegistry.DispatchActivationChanges();
	}



	// ECS callbacks:
	void Scene::EarlyUpdate()
	{
		m_componentRegistry.Dispatch(m_componentRegistry.m_earlyUpdateCallbacks);
	}
	void Scene::FixedUpdate()
	{
		m_componentRegistry.Dispatch(m_componentRegistry.m_fixedUpdateCallbacks);
	}
	void Scene::Update()
	{
		m_componentRegistry.Dispatch(m_componentRegistry.m_updateCallbacks);
	}
	void Scene::LateUpdate()
	{
		m_componentRegistry.Dispatch(m_componentRegistry.m_lateUpdateCallbacks);
	}
	void Scene::OnDestroy()
	{
		m_componentRegistry.DrainDestructionQueue();
	}



	// Registry:
	std::unique_ptr<Entity> Scene::ConstructEntity(const std::string& name, Transform& transform, bool isEnabled)
	{
		return std::unique_ptr<Entity>(new Entity(*this, World::s_nextEntityId++, World::s_nextRuntimeId++, name, transform, isEnabled));
	}
	void Scene::AttachEntity(std::unique_ptr<Entity> pEntity, Entity* pParent)
	{
		// Keep the authored local transform when attaching to the parent:
		if (pParent != nullptr)
		{
			pParent->m_children.push_back(pEntity.get());
			pEntity->m_pParent = pParent;
		}
		const EntityId id = pEntity->GetId();
		m_entities.emplace(id, std::move(pEntity));
	}
	Entity* Scene::ResolveEntity(EntityId entityId, uint64_t runtimeId) const
	{
		// Normal access:
		auto it = m_entities.find(entityId);
		if (it != m_entities.end() && it->second->m_runtimeId == runtimeId)
			return it->second.get();

		// Access to temporary Entity* via DestructionContext for access during OnDestroy():
		const ComponentRegistry::DestructionContext& destruction = m_componentRegistry.m_destructionContext;
		if (destruction.pEntity != nullptr && destruction.entityRuntimeId == runtimeId && destruction.pEntity->GetId() == entityId)
			return destruction.pEntity;

		// Failed access:
		return nullptr;
	}
	void Scene::QueueEntityDestruction(Entity& entity)
	{
		// Queue entity for destruction:
		auto it = m_entities.find(entity.GetId());
		m_componentRegistry.m_pendingEntities.emplace(entity.GetId(), std::move(it->second));
		m_entities.erase(it);
		entity.m_isDestructionQueued = true;

		// Remove all components (transform is removed separately):
		m_componentRegistry.RemoveAllComponents(entity);
		m_componentRegistry.RemoveComponent(entity, entity.m_transform.GetId());
		entity.RemoveFromHierarchy();
	}
	void Scene::QueueSubtreeDestruction(Entity& root)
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
	void Scene::EncapsulateBounds(bool activeOnly, emberMath::Bounds& bounds, bool& hasBounds) const
	{
		for (const auto& [componentId, entry] : m_componentRegistry.m_components)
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
	}
}