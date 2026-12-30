#pragma once
#include "reflectionBuilder.h"
#include "propertyCopier.h"
#include "resourceMapper.h"
#include <cassert>
#include <entt/core/hashed_string.hpp>
#include <functional>



namespace emberEcs
{
	// Public Methods:
	// Add base type:
	template<typename T>
	template<typename BaseType>
	inline ReflectionBuilder<T>& ReflectionBuilder<T>::Base()
	{
		m_factory.template base<BaseType>();
		return *this;
	}



	// Add property by member pointer:
	template<typename T>
	template<auto Member>
	requires std::is_member_object_pointer_v<decltype(Member)>
	inline ReflectionBuilder<T>& ReflectionBuilder<T>::Property(std::string_view name)
	{
		// EnTT hash id:
		const entt::id_type id = entt::hashed_string::value(name.data(), name.size());

		// Compile time checks for Property<&ComponentT::m_member>("member"):
		using Result = std::invoke_result_t<decltype(Member), T&>;	// Result = reference to member variable.
		using Value = std::remove_cvref_t<Result>;					// Value = Result without top-level const, volatile, and reference qualifiers.

		// Register property valueType + read function ptr + write function ptr:
		// Containers with move-only elements:
		if constexpr (HasMoveOnlyElements<Value>())
		{
			// No setter. Getter = wrapper that returns a copyable reference_wrapper to the original container via std::cref().
			m_factory.template data<nullptr, +[](const T& instance)
			{
				return std::cref(instance.*Member);
			}>(id);
		}
		// Individual move-only objects: no setter, expose the value by const reference.
		else if constexpr (!std::is_copy_constructible_v<Value>)
			m_factory.template data<nullptr, Member, entt::as_cref_t>(id);
		// EnTT automatically generates getter and setter from the member pointer.
		else
			m_factory.template data<Member>(id);

		// Attach custom property metadata:
		AttachPropertyMetadata(id, name);

		// Register CopyMember<Member>() as copy method if applicable:
		if constexpr (std::is_assignable_v<Result, Value> && CopyableProperty<Value>)
			m_pCurrentProperty->pCopy = &CopyMember<Member>;
		RegisterResourceMapping<Member>();

		// Return the builder for method chaining: .Property<..>("...").Serializable().Inspectable()...
		return *this;
	}



	// Add property by getter and optional setter:
	template<typename T>
	template<auto Getter, auto Setter>
	requires std::is_member_function_pointer_v<decltype(Getter)>
	inline ReflectionBuilder<T>& ReflectionBuilder<T>::Property(std::string_view name)
	{
		// EnTT hash id:
		const entt::id_type id = entt::hashed_string::value(name.data(), name.size());

		// Compile time checks:
		// 1. by getter       : Property<&ComponentT::GetMember>("member")							-> hasSetter = false
		// 2. by getter+setter: Property<&ComponentT::GetMember, &ComponentT::SetMember>("member")	-> hasSetter = true
		constexpr bool hasSetter = !std::is_null_pointer_v<decltype(Setter)>;
		constexpr bool canReadConst = std::is_invocable_v<decltype(Getter), const T&>;
		using Result = std::invoke_result_t<decltype(Getter), T&>;	// Result = return type of getter.
		using Value = std::remove_cvref_t<Result>;					// Value = Result without top-level const, volatile, and reference qualifiers.

		// Register property valueType + read function ptr + write function ptr:
		// Containers with move-only elements:
		if constexpr (std::is_lvalue_reference_v<Result> && HasMoveOnlyElements<Value>())
		{
			// No setter. Getter = wrapper that returns a copyable reference_wrapper to the original container via std::cref().
			using Instance = std::conditional_t<canReadConst, const T, T>;
			m_factory.template data<nullptr, +[](Instance& instance)
			{
				return std::cref(std::invoke(Getter, instance));
			}>(id);
		}
		// Individual move-only objects: no setter, expose the value by const reference.
		else if constexpr (std::is_lvalue_reference_v<Result> && !std::is_copy_constructible_v<Value>)
			m_factory.template data<nullptr, Getter, entt::as_cref_t>(id);
		// Getter/(Setter/nullptr) pair: provided setter and getter.
		else
			m_factory.template data<Setter, Getter>(id);

		// Attach custom property metadata:
		AttachPropertyMetadata(id, name);

		// Register CopyProperty<Getter, Setter>() as copy method if applicable:
		if constexpr (hasSetter && canReadConst && CopyableProperty<Value>)
			m_pCurrentProperty->pCopy = &CopyProperty<Getter, Setter>;

		// Return the builder for method chaining: .Property<..>("...").Serializable().Inspectable()...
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
	template<auto Copy>
	inline ReflectionBuilder<T>& ReflectionBuilder<T>::CopyWith()
	{
		assert(m_pCurrentProperty);
		if constexpr (std::is_member_object_pointer_v<decltype(Copy)>)
		{
			m_pCurrentProperty->pCopy = &CopyMember<Copy>;
			RegisterResourceMapping<Copy>();
		}
		else
			m_pCurrentProperty->pCopy = &InvokeCopyMethod<Copy>;
		return *this;
	}
    template<typename T>
    inline ReflectionBuilder<T>& ReflectionBuilder<T>::Range(const RangeProperty& range)
    {
        assert(m_pCurrentProperty);
        m_pCurrentProperty->range = range;
        return *this;
    }



	// Add enum names:
	template<typename T>
	template<auto Value>
	inline ReflectionBuilder<T>& ReflectionBuilder<T>::EnumValue(const char* pName)
	{
		static_assert(std::is_enum_v<T> && std::is_same_v<T, decltype(Value)>);
		m_factory.template data<Value>(pName);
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



	// Property registration:
	template<typename T>
	inline void ReflectionBuilder<T>::AttachPropertyMetadata(entt::id_type id, std::string_view name)
	{
		// Attach custom property metadata:
		m_factory.template custom<PropertyMetadata>(PropertyMetadata
		{
			.name = std::string(name),
			.readOnly = entt::resolve<T>().data(id).is_const()
		});

		// Pointer to stored metadata, gives chained calls access to the PropertyMetadata:
		m_pCurrentProperty = static_cast<PropertyMetadata*>(entt::resolve<T>().data(id).custom());
	}
	template<typename T>
	template<typename Value>
	consteval bool ReflectionBuilder<T>::HasMoveOnlyElements()
	{
		if constexpr (requires { typename Value::value_type; })
		{
			using Element = typename Value::value_type;
			// Prevent infinite recursion if a type defines itself as its value_type:
			if constexpr (!std::is_same_v<Element, Value>)
				// Check if the element itself is non-copyable or contains non-copyable elements:
				return !std::is_copy_constructible_v<Element> || HasMoveOnlyElements<Element>();
		}
		return false;
	}



	// Copying:
	template<typename T>
	template<auto Member>
	inline bool ReflectionBuilder<T>::CopyMember(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context)
	{
		// Retrieve typed component pointers from the type-erased meta_any wrappers:
		const T* pSource = source.try_cast<T>();
		T* pDestination = destination.try_cast<T>();
		if (pSource == nullptr || pDestination == nullptr)
			return false;

		// Copy member variable directly:
		using Value = std::remove_cvref_t<decltype(pSource->*Member)>;
		pDestination->*Member = PropertyCopier<Value>::Copy(pSource->*Member, context);
		return true;
	}
	template<typename T>
	template<auto Getter, auto Setter>
	inline bool ReflectionBuilder<T>::CopyProperty(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context)
	{
		// Retrieve typed component pointers from the type-erased meta_any wrappers:
		const T* pSource = source.try_cast<T>();
		T* pDestination = destination.try_cast<T>();
		if (pSource == nullptr || pDestination == nullptr)
			return false;

		// Copy property via getter and setter:
		using Value = std::remove_cvref_t<std::invoke_result_t<decltype(Getter), const T&>>;
		const Value& value = std::invoke(Getter, *pSource);
		std::invoke(Setter, *pDestination, PropertyCopier<Value>::Copy(value, context));
		return true;
	}
	template<typename T>
	template<auto Method>
	inline bool ReflectionBuilder<T>::InvokeCopyMethod(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context)
	{
		// Retrieve typed component pointers from the type-erased meta_any wrappers:
		const T* pSource = source.try_cast<T>();
		T* pDestination = destination.try_cast<T>();
		if (pSource == nullptr || pDestination == nullptr)
			return false;

		// Invoke custom copy method registered via CopyWith():
		if constexpr (std::is_invocable_v<decltype(Method), T&, const T&, const CopyContext&>)
			(pDestination->*Method)(*pSource, context);
		else
			(pDestination->*Method)(*pSource);
		return true;
	}
	template<typename T>
	template<auto Member>
	inline void ReflectionBuilder<T>::RegisterResourceMapping()
	{
		using Value = std::remove_cvref_t<std::invoke_result_t<decltype(Member), T&>>;
		if constexpr (ResourceMapper<Value>::s_ownsResources)
			m_pCurrentProperty->pMapResources = &MapMemberResources<Member>;
	}
	template<typename T>
	template<auto Member>
	inline bool ReflectionBuilder<T>::MapMemberResources(entt::meta_any& source, entt::meta_any& destination, const std::string& ownerName, emberCore::ResourceMap& resourceMap)
	{
		// Retrieve typed component pointers from the type-erased meta_any wrappers:
		T* pSource = source.try_cast<T>();
		T* pDestination = destination.try_cast<T>();
		if (pSource == nullptr || pDestination == nullptr)
			return false;

		using Value = std::remove_cvref_t<decltype(pSource->*Member)>;
		ResourceMapper<Value>::Map(pSource->*Member, pDestination->*Member, ownerName, resourceMap);
		return true;
	}
}