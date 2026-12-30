#include "reflectionProperty.h"
#include <utility>



namespace emberEcs
{
	// Public Methods:
	// Constructor:
    ReflectionProperty::ReflectionProperty(entt::id_type id, entt::meta_data data)
        : m_id(id), m_data(data)
	{

	}


	
    // Getters:
    bool ReflectionProperty::IsValid() const
    {
        return static_cast<bool>(m_data);
    }
    entt::id_type ReflectionProperty::GetId() const
    {
        return m_id;
    }
    entt::meta_type ReflectionProperty::GetType() const
    {
        return IsValid() ? m_data.type() : entt::meta_type{};
    }
    const PropertyMetadata* ReflectionProperty::GetMetadata() const
    {
        return IsValid() ? static_cast<const PropertyMetadata*>(m_data.custom()) : nullptr;
    }



    // Invokes the registered getter/setter:
    entt::meta_any ReflectionProperty::Getter(entt::meta_handle instance) const
    {
        return IsValid() ? m_data.get(std::move(instance)) : entt::meta_any{};
    }
    bool ReflectionProperty::Setter(entt::meta_handle instance, entt::meta_any value) const
    {
        return IsValid() && m_data.set(std::move(instance), std::move(value));
    }
	bool ReflectionProperty::Copy(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context) const
	{
		const PropertyMetadata* pMetadata = GetMetadata();
		return pMetadata != nullptr && pMetadata->pCopy != nullptr && pMetadata->pCopy(source, destination, context);
	}
	bool ReflectionProperty::MapResources(entt::meta_any& source, entt::meta_any& destination, const std::string& ownerName, emberCore::ResourceMap& resourceMap) const
	{
		const PropertyMetadata* pMetadata = GetMetadata();
		return pMetadata != nullptr && pMetadata->pMapResources != nullptr && pMetadata->pMapResources(source, destination, ownerName, resourceMap);
	}
}