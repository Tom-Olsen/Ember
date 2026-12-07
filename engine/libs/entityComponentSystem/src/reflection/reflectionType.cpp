#include "reflectionType.h"
#include <algorithm>
#include <entt/core/hashed_string.hpp>



namespace emberEcs
{
	// Public Methods:
	// Constructor:
    ReflectionType::ReflectionType(entt::meta_type type)
        : m_type(type)
	{

	}


		
	// Getters:
    bool ReflectionType::IsValid() const
    {
        return static_cast<bool>(m_type);
    }
    entt::id_type ReflectionType::GetId() const
    {
        return IsValid() ? m_type.id() : entt::id_type{};
    }
    std::string_view ReflectionType::GetName() const
    {
        return IsValid() ? m_type.info().name() : std::string_view{};
    }
    ReflectionProperty ReflectionType::GetProperty(entt::id_type id) const
    {
        return ReflectionProperty(id, IsValid() ? m_type.data(id) : entt::meta_data{});
    }
    ReflectionProperty ReflectionType::GetProperty(std::string_view name) const
    {
        const entt::id_type id = entt::hashed_string::value(name.data(), name.size());
        return GetProperty(id);
    }
    std::vector<ReflectionProperty> ReflectionType::GetProperties() const
    {
        if (!IsValid())
            return {};

		// Collect the properties registered directly on this type:
        std::vector<ReflectionProperty> properties;
        for (auto [id, data] : m_type.data())
            properties.emplace_back(id, data);

		// Recursively add inherited properties, skipping IDs already in the list:
        for (auto [id, type] : m_type.base())
        {
            for (const ReflectionProperty& property : ReflectionType(type).GetProperties())
            {
                if (std::ranges::find(properties, property.GetId(), &ReflectionProperty::GetId) == properties.end())
                    properties.push_back(property);
            }
        }
        return properties;
    }
}