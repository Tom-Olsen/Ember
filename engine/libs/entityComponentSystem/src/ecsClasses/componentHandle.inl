#pragma once
#include "componentHandle.h"
#include "componentRegistry.h"
#include <entt/meta/meta.hpp>



namespace emberEcs
{
	// Access:
	template<typename T>
	inline bool ComponentHandle<T>::IsValid() const
	{
		return Resolve() != nullptr;
	}
	template<typename T>
	inline T* ComponentHandle<T>::Get() const
	{
		return dynamic_cast<T*>(Resolve());
	}
	template<typename T>
	inline T* ComponentHandle<T>::operator->() const
	{
		return Get();
	}
	template<typename T>
	inline entt::meta_any ComponentHandle<T>::GetComponentAsMeta() const
	{
		return ComponentRegistry::ResolveComponentAsMeta(m_componentId, m_runtimeId);
	}



	// Constructor:
	template<typename T>
	inline ComponentHandle<T>::ComponentHandle(ComponentId componentId, uint64_t runtimeId)
		: m_componentId(componentId), m_runtimeId(runtimeId)
	{

	}



	// Access:
	template<typename T>
	inline Component* ComponentHandle<T>::Resolve() const
	{
		return m_runtimeId == 0 ? nullptr : ComponentRegistry::Resolve(m_componentId, m_runtimeId);
	}
}



// Hash support for unordered containers:
template<typename T>
inline std::size_t std::hash<emberEcs::ComponentHandle<T>>::operator()(const emberEcs::ComponentHandle<T>& handle) const
{
	// Runtime IDs are unique across all components.
	return std::hash<uint64_t>{}(handle.m_runtimeId);
}