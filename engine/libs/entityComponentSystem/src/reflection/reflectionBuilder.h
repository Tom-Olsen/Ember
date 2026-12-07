#pragma once
#include "properties.h"
#include "propertyMetadata.h"
#include <entt/meta/factory.hpp>
#include <string_view>



namespace emberEcs
{
	template<typename T>
	class ReflectionBuilder
	{
		// Friends:
    	friend class Reflection;

	private: // Members:
	    entt::meta_factory<T> m_factory;
    	PropertyMetadata* m_pCurrentProperty = nullptr;

	public: // Methods:
		// Add base type:
		template<typename BaseType>
		ReflectionBuilder& Base();

		// Add property:
		template<auto Getter, auto Setter = nullptr>
	    ReflectionBuilder& Property(std::string_view name);

		// Flags:
	    ReflectionBuilder& Serializable();
	    ReflectionBuilder& Inspectable();
	    ReflectionBuilder& ReadOnly();

		// Optional properties:
	    ReflectionBuilder& Range(const RangeProperty& range);

		// Add enum names:
		template<auto Value>
		ReflectionBuilder& EnumValue(const char* pName);

	private: // Methods:
		// Constructor:
		explicit ReflectionBuilder();
	};
}
#include "reflectionBuilder.inl"