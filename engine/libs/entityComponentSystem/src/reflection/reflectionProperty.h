#pragma once
#include "copyContext.h"
#include "properties.h"
#include "propertyMetadata.h"
#include <entt/meta/meta.hpp>



namespace emberEcs
{
    class ReflectionProperty
    {
    private: // Members:
        entt::id_type m_id;
        entt::meta_data m_data;

    public: // Methods:
		// Constructor:
        ReflectionProperty(entt::id_type id, entt::meta_data data);

        // Getters:
        bool IsValid() const;
        entt::id_type GetId() const;
        entt::meta_type GetType() const;
        const PropertyMetadata* GetMetadata() const;

        // Invokes the registered getter/setter:
        entt::meta_any Getter(entt::meta_handle instance) const;
        bool Setter(entt::meta_handle instance, entt::meta_any value) const;
		bool Copy(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context) const;
		bool MapResources(entt::meta_any& source, entt::meta_any& destination, const std::string& ownerName, emberCore::ResourceMap& resourceMap) const;
    };
}