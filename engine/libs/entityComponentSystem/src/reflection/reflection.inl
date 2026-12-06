#pragma once
#include "reflection.h"
#include <entt/core/type_info.hpp>
#include <entt/meta/resolve.hpp>



namespace emberEcs
{
	// Register new component type T:
	template<typename T>
	inline ReflectionBuilder<T> Reflection::Register()
	{
	    return ReflectionBuilder<T>();
	}



	// Getters:
	template<typename T>
	inline bool Reflection::IsRegistered()
	{
		return GetType<T>().IsValid();
	}
	template<typename T>
	inline ReflectionType Reflection::GetType()
	{
		return ReflectionType(entt::resolve(entt::type_id<T>()));
	}
}