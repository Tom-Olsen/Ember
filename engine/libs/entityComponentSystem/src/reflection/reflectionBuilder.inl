#pragma once
#include "reflectionBuilder.h"
#include <cassert>
#include <entt/core/hashed_string.hpp>



namespace emberEcs
{
	// Public Methods:
	// Add property:
    template<typename T>
    template<auto Getter, auto Setter>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::Property(std::string_view name)
    {
		// Generate propertyId by hashing its name:
        const entt::id_type id = entt::hashed_string::value(name.data(), name.size());

        // Register property with its Setter/Getter methods and attach metadata:
        m_factory.template data<Setter, Getter>(id)
			.template custom<PropertyMetadata>(PropertyMetadata{.name = std::string(name)});

        // Retrieve the metadata stored by EnTT:
        m_pCurrentProperty = static_cast<PropertyMetadata*>(entt::resolve<T>().data(id).custom());

        return *this;
    }


    // Flags:
    template<typename T>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::Serializable()
    {
        assert(m_pCurrentProperty);
        m_pCurrentProperty->serializable = true;
        return *this;
    }
    template<typename T>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::Inspectable()
    {
        assert(m_pCurrentProperty);
        m_pCurrentProperty->inspectable = true;
        return *this;
    }
    template<typename T>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::ReadOnly()
    {
        assert(m_pCurrentProperty);
        m_pCurrentProperty->readOnly = true;
        return *this;
    }



    // Optional properties:
    template<typename T>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::Range(const RangeProperty& range)
    {
        assert(m_pCurrentProperty);
        m_pCurrentProperty->range = range;
        return *this;
    }



	// Private Methods:
	// Constructor:
    template<typename T>
    inline ReflectionBuilder<T>::ReflectionBuilder()
    {
		// Generate typeId by hashing type name:
		constexpr std::string_view name = entt::type_name<T>::value();
        const entt::id_type id = entt::hashed_string::value(name.data(), name.size());
        m_factory.type(id);
    }
}