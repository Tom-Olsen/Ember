#include "entityHandle.h"
#include "world.h"



namespace emberEcs
{
	// Public Methods:
	// Access:
	bool EntityHandle::IsValid() const
	{
		return Get() != nullptr;
	}
	Entity* EntityHandle::Get() const
	{
		return m_runtimeId == 0 ? nullptr : World::ResolveEntity(m_entityId, m_runtimeId);
	}
	Entity* EntityHandle::operator->() const
	{
		return Get();
	}



	// Private Methods:
	// Constructor:
	EntityHandle::EntityHandle(EntityId entityId, uint64_t runtimeId)
		: m_entityId(entityId), m_runtimeId(runtimeId)
	{

	}
}



// Hash support for unordered containers:
std::size_t std::hash<emberEcs::EntityHandle>::operator()(const emberEcs::EntityHandle& handle) const
{
	// Runtime IDs are unique across all entities.
	return std::hash<uint64_t>{}(handle.m_runtimeId);
}