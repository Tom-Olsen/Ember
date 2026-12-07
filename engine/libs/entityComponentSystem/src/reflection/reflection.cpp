#include "reflection.h"
#include <entt/core/hashed_string.hpp>
#include <entt/meta/resolve.hpp>



namespace emberEcs
{
    // Public Methods:
    // Getters:
    ReflectionType Reflection::GetType(std::string_view name)
	{
		const entt::id_type id = entt::hashed_string::value(name.data(), name.size());
    	return GetType(id);
	}
    ReflectionType Reflection::GetType(entt::id_type id)
	{
    	return ReflectionType(entt::resolve(id));
	}
    ReflectionType Reflection::GetType(const entt::type_info& typeInfo)
    {
        return ReflectionType(entt::resolve(typeInfo));
    }
    std::vector<ReflectionType> Reflection::GetTypes()
	{
    	std::vector<ReflectionType> types;
    	for (auto [id, type] : entt::resolve())
    	    types.emplace_back(type);
    	return types;
	}
}