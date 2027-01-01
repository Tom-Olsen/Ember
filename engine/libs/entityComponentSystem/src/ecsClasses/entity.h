#pragma once
#include "activityFilter.h"
#include "componentHandle.h"
#include "entityHandle.h"
#include "entityId.h"
#include "sceneHandle.h"
#include <memory>
#include <stdint.h>
#include <string>
#include <vector>



// Forward declarations:
namespace emberMath
{
	struct Float4x4;
}



namespace emberEcs
{
	// Forward declarations:
	class Component;
	class ComponentRegistry;
	class CopyContext;
	class CopyOperation;
	class Scene;
	class Transform;



	class Entity
	{
		// Friends:
		friend class Component;
		friend class ComponentRegistry;
		friend class CopyOperation;
		friend class Scene;
		friend class Transform;
		friend struct std::default_delete<Entity>;	// gives default deleter access to private destructor.

	private: // Members:
		Scene* m_pScene;							// owns this entity, changes when it is parented into another scene.
		EntityId m_entityId;
		uint64_t m_runtimeId;
		std::string m_name;
		bool m_isEnabled;
		bool m_isDestructionQueued = false;
		Transform& m_transform;
		Entity* m_pParent = nullptr;
		std::vector<Entity*> m_children;
		std::vector<ComponentId> m_componentIds;	// ids of all attached components in order of attachement.

	public: // Methods:
		// Non-copyable:
		Entity(const Entity&) = delete;
		Entity& operator=(const Entity&) = delete;

		// Non-movable:
		Entity(Entity&& other) noexcept = delete;
		Entity& operator=(Entity&& other) noexcept = delete;

		// Setters:
		void SetName(const std::string& name);
		void SetScene(SceneHandle scene);
		void SetIsEnabled(bool isEnabled);

		// Getters:
		EntityId GetId() const;
		EntityHandle GetHandle() const;
		const std::string& GetName() const;
		SceneHandle GetScene() const;
		bool GetIsEnabled() const;
		bool GetIsActive() const;
		ComponentHandle<Transform> GetTransform() const;

		// Hierarchy:
		EntityHandle GetParent() const;
		std::vector<EntityHandle> GetChildren() const;
		std::vector<EntityHandle> GetAncestors() const;
		void SetParent(EntityHandle parent);
		void SetChild(EntityHandle child);
		void SetChildren(const std::vector<EntityHandle>& children);
		void DetachChild(EntityHandle child);

		// Entity management:
		EntityHandle Copy(Entity* pNewParent = nullptr) const;
		EntityHandle Copy(Entity* pNewParent, CopyContext* pCopyContext) const;
		EntityHandle CopyWithoutChildren(Entity* pNewParent = nullptr) const;
		EntityHandle CopyWithoutChildren(Entity* pNewParent, CopyContext* pCopyContext) const;
		void Destroy();
		void DestroyAndReparentChildren();

		// Components:
		template<typename T>
		bool HasComponent() const;
		template<typename T>
		ComponentHandle<T> GetComponent(uint32_t index = 0) const;
		template<typename T>
		std::vector<ComponentHandle<T>> GetComponents() const;
		std::vector<ComponentHandle<Component>> GetComponents() const;
		template<typename T>
		ComponentHandle<T> AddComponent();
		template<typename T>
		ComponentHandle<T> FindComponent(ComponentId id) const;
		template<typename T>
		void RemoveComponent(ComponentHandle<T> handle);

	private: // Methods:
		// Constructor/Destructor:
		Entity(Scene& scene, EntityId entityId, uint64_t runtimeId, const std::string& name, Transform& transform, bool isEnabled);
		~Entity();

		// Search:
		bool Matches(ActivityFilter filter) const;

		// Hierarchy:
		void UnlinkFromParent();	// hard unlink, only removes this from parents m_children, does not update transform etc.
		void RemoveFromHierarchy();
		void Reattach(Entity* pParent, Scene& scene, const emberMath::Float4x4& localToParent);	// changes parent and scene, then updates the active state.
		std::vector<Entity*> GetSubtree();	// this entity followed by all its descendants, parents before children.
	};
}