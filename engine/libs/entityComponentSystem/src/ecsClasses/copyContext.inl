#pragma once
#include "copyContext.h"



namespace emberEcs
{
	// Public Methods:
	// Lookup:
	template<typename T>
	inline ComponentHandle<T> CopyContext::FindCopy(ComponentHandle<T> source) const
	{
		// Typed and base handles to the same component share one mapping.
		const ComponentHandle<Component> key(source.m_componentId, source.m_runtimeId);
		const auto it = m_components.find(key);
		if (it == m_components.end())
			return {};
		return ComponentHandle<T>(it->second.m_componentId, it->second.m_runtimeId);
	}
	template<typename T>
	inline emberCore::ResourceHandle<T> CopyContext::FindCopy(emberCore::ResourceHandle<T> source) const
	{
		return m_resources.FindCopy(source);
	}



	// Property copying:
	template<typename T>
	inline ComponentHandle<T> CopyContext::Remap(ComponentHandle<T> source) const
	{
		const ComponentHandle<T> copy = FindCopy(source);
		if (copy == ComponentHandle<T>())
			return source.IsValid() ? source : ComponentHandle<T>();
		return copy;
	}
	template<typename T>
	inline emberCore::ResourceHandle<T> CopyContext::Remap(emberCore::ResourceHandle<T> source) const
	{
		return m_resources.Remap(source);
	}
}