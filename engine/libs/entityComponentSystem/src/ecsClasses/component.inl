#pragma once
#include "component.h"
#include "entity.inl"



namespace emberEcs
{
	// Templated methods:
	template<typename T>
	inline ComponentHandle<T> Component::GetComponent(uint32_t index) const
	{
		const Entity* pEntity = GetEntity().Get();
		return pEntity != nullptr ? pEntity->GetComponent<T>(index) : ComponentHandle<T>();
	}
}