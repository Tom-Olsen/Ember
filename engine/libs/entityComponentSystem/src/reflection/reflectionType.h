#pragma once
#include "reflectionProperty.h"
#include <entt/meta/meta.hpp>
#include <string_view>
#include <vector>



namespace emberEcs
{
    class ReflectionType
    {
    private: // Members:
        entt::meta_type m_type;

    public: // Methods:
		// Constructor:
        explicit ReflectionType(entt::meta_type type);

        // Getters:
        bool IsValid() const;
        entt::id_type GetId() const;
        std::string_view GetName() const;
        ReflectionProperty GetProperty(entt::id_type id) const;
        ReflectionProperty GetProperty(std::string_view name) const;
        std::vector<ReflectionProperty> GetProperties() const;
    };
}