#pragma once
#include "copyContext.h"
#include <array>
#include <concepts>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <vector>



namespace emberEcs
{
	template<typename T>
	class PropertyCopier
	{
	private: // Members:
		// These bools determine which copy path gets taken by a property:
		static constexpr bool s_hasContextCopy = requires(const T& value, const CopyContext& context) { { value.Copy(context) } -> std::same_as<T>; };
		static constexpr bool s_hasCopy = requires(const T& value) { { value.Copy() } -> std::same_as<T>; };

	public: // Methods:
		static T Copy(const T& source, const CopyContext& context) requires (s_hasContextCopy || s_hasCopy || std::is_copy_constructible_v<T>);
	};



	// ECS handles:
	template<>
	class PropertyCopier<EntityHandle>
	{
	public: // Methods:
		// Reference remapping: an EntityHandle to an entity inside the copy is redirected to that entity's copy.
		static EntityHandle Copy(EntityHandle source, const CopyContext& context);
	};
	template<typename T>
	class PropertyCopier<ComponentHandle<T>>
	{
	public: // Methods:
		// Reference remapping: a ComponentHandle<T> to a component inside the copy is redirected to that component's copy.
		static ComponentHandle<T> Copy(ComponentHandle<T> source, const CopyContext& context);
	};




	// Resource handles:
	template<typename T>
	class PropertyCopier<emberCore::ResourceHandle<T>>
	{
	public: // Methods:
		// Reference remapping: a handle to a resource owned inside the copy is redirected to that resource's copy.
		static emberCore::ResourceHandle<T> Copy(emberCore::ResourceHandle<T> source, const CopyContext& context);
	};



	// Concept that checks if T is copyable at all, be it via .Copy(context), .Copy() or default copy construction:
	template<typename T>
	concept CopyableProperty = requires(const T& value, const CopyContext& context)
	{
		{ PropertyCopier<T>::Copy(value, context) } -> std::same_as<T>;
	};



	// PropertyCopier specialization for std::vector with recursive element copy:
	template<typename T, typename Allocator>
	class PropertyCopier<std::vector<T, Allocator>>
	{
	public: // Methods:
		static std::vector<T, Allocator> Copy(const std::vector<T, Allocator>& source, const CopyContext& context) requires CopyableProperty<T>;
	};



	// PropertyCopier specialization for std::array with recursive element copy:
	template<typename T, std::size_t N>
	class PropertyCopier<std::array<T, N>>
	{
	public: // Methods:
		static std::array<T, N> Copy(const std::array<T, N>& source, const CopyContext& context) requires CopyableProperty<T>;
	};



	// PropertyCopier specialization for std::optional:
	template<typename T>
	class PropertyCopier<std::optional<T>>
	{
	public: // Methods:
		static std::optional<T> Copy(const std::optional<T>& source, const CopyContext& context) requires CopyableProperty<T>;
	};
}
#include "propertyCopier.inl"