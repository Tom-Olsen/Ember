#include "scene.h"
#include "component.h"
#include "componentRegistry.inl"
#include "entity.h"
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
	void Scene::SetIsEnabled(bool isEnabled)
	{
		if (m_isEnabled == isEnabled || m_isDestructionQueued)
			return;

		// Update all components before running any callback:
		m_isEnabled = isEnabled;
		for (EntityHandle root : GetRootEntities())
			World::s_componentRegistry.UpdateSubtreeComponentActiveStates(*root.Get());
		World::s_componentRegistry.DispatchActivationChanges();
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
	bool Scene::GetIsEnabled() const
	{
		return m_isEnabled;
	}



	// Entity management:
	EntityHandle Scene::CreateEntity(const std::string& name, bool isEnabled, Entity* pParent)
	{
		// The parent picks the scene:
		if (pParent != nullptr && pParent->m_pScene != this)
			return pParent->m_pScene->CreateEntity(name, isEnabled, pParent);

		if (!World::s_isInitialized || m_isDestructionQueued || (pParent != nullptr && pParent->m_isDestructionQueued))
			return {};

		// Create entity with transform component:
		const ComponentRegistry::ComponentEntry transform = World::s_componentRegistry.Construct<Transform>();
		std::unique_ptr<Entity> pEntity = ConstructEntity(name, *static_cast<Transform*>(transform.pComponent), isEnabled);
		const EntityHandle handle = pEntity->GetHandle();

		// Attach transform to entity and entity to scene and parent (if any):
		World::s_componentRegistry.AttachComponent(*pEntity, transform);
		AttachEntity(std::move(pEntity), pParent);

		// Iniitilize transform (OnCreate + OnActivate if active):
		World::s_componentRegistry.InitializeComponent(*transform.pComponent);
		return handle;
	}
	EntityHandle Scene::FindEntity(EntityId entityId, ActivityFilter filter) const
	{
		auto it = m_entities.find(entityId);
		return it != m_entities.end() && it->second->Matches(filter) ? it->second->GetHandle() : EntityHandle();
	}
	std::vector<EntityHandle> Scene::FindEntities(const std::string& name, ActivityFilter filter) const
	{
		std::vector<EntityHandle> matches;
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->GetName() == name && pEntity->Matches(filter))
				matches.push_back(pEntity->GetHandle());
		}
		return matches;
	}
	std::vector<EntityHandle> Scene::GetEntities(ActivityFilter filter) const
	{
		std::vector<EntityHandle> handles;
		handles.reserve(m_entities.size());
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->Matches(filter))
				handles.push_back(pEntity->GetHandle());
		}
		return handles;
	}
	std::vector<EntityHandle> Scene::GetRootEntities(ActivityFilter filter) const
	{
		std::vector<EntityHandle> roots;
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->m_pParent == nullptr && pEntity->Matches(filter))
				roots.push_back(pEntity->GetHandle());
		}
		return roots;
	}
	uint32_t Scene::GetEntityCount(ActivityFilter filter) const
	{
		uint32_t count = 0;
		for (const auto& [entityId, pEntity] : m_entities)
		{
			if (pEntity->Matches(filter))
				count++;
		}
		return count;
	}



	// Private Methods:
	// Constructor/Destructor:
	Scene::Scene(uint64_t runtimeId, const std::string& name, bool isEnabled)
		: m_runtimeId(runtimeId)
		, m_name(name)
		, m_isEnabled(isEnabled)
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
		World::s_componentRegistry.DispatchActivationChanges();
	}
	void Scene::DestroyEntityAndReparentChildren(EntityId entityId)
	{
		// Skip if entityId doesnt exist:
		auto it = m_entities.find(entityId);
		if (it == m_entities.end())
			return;

		// Destroy entity and reparent its children to entities parent:
		QueueEntityDestruction(*it->second);
		World::s_componentRegistry.DispatchActivationChanges();
	}
	void Scene::Destroy()
	{
		// Flag first, so callbacks can't destroy the scene again or add entities to it:
		m_isDestructionQueued = true;

		// Destroy all root entities, this ensures correct ordering, descendents first:
		for (EntityHandle root : GetRootEntities())
			QueueSubtreeDestruction(*root.Get());

		World::s_componentRegistry.DispatchActivationChanges();
	}
	void Scene::AdoptSubtree(Entity& root)
	{
		// Entities and components stay where they are in memory, only the ownership changes:
		for (Entity* pEntity : root.GetSubtree())
		{
			m_entities.insert(pEntity->m_pScene->m_entities.extract(pEntity->GetId()));
			pEntity->m_pScene = this;
		}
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

		// Failed access:
		return nullptr;
	}
	void Scene::QueueEntityDestruction(Entity& entity)
	{
		// Queue entity for destruction:
		auto it = m_entities.find(entity.GetId());
		World::s_componentRegistry.m_pendingEntities.emplace(entity.GetId(), std::move(it->second));
		m_entities.erase(it);
		entity.m_isDestructionQueued = true;

		// Remove all components (transform is removed separately):
		World::s_componentRegistry.RemoveAllComponents(entity);
		World::s_componentRegistry.RemoveComponent(entity, entity.m_transform.GetId());
		entity.RemoveFromHierarchy();
	}
	void Scene::QueueSubtreeDestruction(Entity& root)
	{
		// Queue destruction in reversed order, so descendents come first:
		const std::vector<Entity*> subtree = root.GetSubtree();
		for (auto it = subtree.rbegin(); it != subtree.rend(); it++)
			QueueEntityDestruction(**it);
	}
}