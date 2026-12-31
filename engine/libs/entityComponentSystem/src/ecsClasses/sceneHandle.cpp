#include "sceneHandle.h"
#include "world.h"



namespace emberEcs
{
	// Public Methods:
	// Access:
	bool SceneHandle::IsValid() const
	{
		return Get() != nullptr;
	}
	Scene* SceneHandle::Get() const
	{
		return m_runtimeId == 0 ? nullptr : World::ResolveScene(m_runtimeId);
	}
	Scene* SceneHandle::operator->() const
	{
		return Get();
	}



	// Private Methods:
	// Constructor:
	SceneHandle::SceneHandle(uint64_t runtimeId)
		: m_runtimeId(runtimeId)
	{

	}
}



// Hash support for unordered containers:
std::size_t std::hash<emberEcs::SceneHandle>::operator()(const emberEcs::SceneHandle& handle) const
{
	// Runtime IDs are unique across all scenes.
	return std::hash<uint64_t>{}(handle.m_runtimeId);
}