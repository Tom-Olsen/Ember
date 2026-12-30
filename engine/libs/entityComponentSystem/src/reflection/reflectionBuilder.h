#pragma once
#include "properties.h"
#include "propertyMetadata.h"
#include <entt/meta/factory.hpp>
#include <string_view>
#include <type_traits>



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

		// Add property by member pointer:
		template<auto Member>
		requires std::is_member_object_pointer_v<decltype(Member)>
		ReflectionBuilder& Property(std::string_view name);

		// Add property by getter and optional setter:
		template<auto Getter, auto Setter = nullptr>
		requires std::is_member_function_pointer_v<decltype(Getter)>
		ReflectionBuilder& Property(std::string_view name);

		// Flags:
	    ReflectionBuilder& Serializable();
	    ReflectionBuilder& Inspectable();
	    ReflectionBuilder& ReadOnly();

		// Optional properties:
		// Allows to overwrite the automatically generated copy behaviour:
		// CopyWith<&T::m_member>()			-> makes it so the member is copied directly using PropertyCopier, bypassing the registered getters and setter.
		// CopyWith<&T::CustomCopyMethod>()	-> delegates copying to the provided custom method.
		template<auto Copy>
		ReflectionBuilder& CopyWith();
	    ReflectionBuilder& Range(const RangeProperty& range);

		// Add enum names:
		template<auto Value>
		ReflectionBuilder& EnumValue(const char* pName);

	private: // Methods:
		// Constructor:
		explicit ReflectionBuilder();

		// Property registration:
		void AttachPropertyMetadata(entt::id_type id, std::string_view name);
		template<typename Value>
		static consteval bool HasMoveOnlyElements();

		// Copying:
		template<auto Member>
		static bool CopyMember(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context);
		template<auto Getter, auto Setter>
		static bool CopyProperty(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context);
		template<auto Method>
		static bool InvokeCopyMethod(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context);
		template<auto Member>
		void RegisterResourceMapping();
		template<auto Member>
		static bool MapMemberResources(entt::meta_any& source, entt::meta_any& destination, const std::string& ownerName, emberCore::ResourceMap& resourceMap);
	};
}
#include "reflectionBuilder.inl"