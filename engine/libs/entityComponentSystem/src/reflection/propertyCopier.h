#pragma once
#include "copyContext.h"
#include <array>
#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>



namespace emberEcs
{
	template<typename T>
	class PropertyCopier
	{
	private: // Members:
		// These bools determine which copy path gets taken by a property:
		static constexpr bool s_hasContextCopy = requires(const T& value, const CopyContext& context) { { value.Copy(context) } -> std::same_as<T>; };
		static constexpr bool s_hasResourceMapCopy = requires(const T& value, const emberCore::ResourceMap& resourceMap) { { value.Copy(resourceMap) } -> std::same_as<T>; };
		static constexpr bool s_hasCopy = requires(const T& value) { { value.Copy() } -> std::same_as<T>; };

	public: // Methods:
		static T Copy(const T& source, const CopyContext& context)
		requires (s_hasContextCopy || s_hasResourceMapCopy || s_hasCopy || std::is_copy_constructible_v<T>)
		{
			if constexpr (s_hasContextCopy)
				return source.Copy(context);
			else if constexpr (s_hasResourceMapCopy)
				return source.Copy(context.GetResourceMap());
			else if constexpr (s_hasCopy)
				return source.Copy();
			else
				return source;
		}
	};



	// ECS handles:
	template<>
	class PropertyCopier<EntityHandle>
	{
	public: // Methods:
		// Reference remapping: an EntityHandle to an entity inside the copy is redirected to that entity's copy.
		static EntityHandle Copy(EntityHandle source, const CopyContext& context)
		{
			return context.Remap(source);
		}
	};
	template<typename T>
	class PropertyCopier<ComponentHandle<T>>
	{
	public: // Methods:
		// Reference remapping: a ComponentHandle<T> to a component inside the copy is redirected to that component's copy.
		static ComponentHandle<T> Copy(ComponentHandle<T> source, const CopyContext& context)
		{
			return context.Remap(source);
		}
	};



	// Resource handles:
	template<typename T>
	class PropertyCopier<emberCore::ResourceHandle<T>>
	{
	public: // Methods:
		// Reference remapping: a handle to a resource owned inside the copy is redirected to that resource's copy.
		static emberCore::ResourceHandle<T> Copy(emberCore::ResourceHandle<T> source, const CopyContext& context)
		{
			return context.Remap(source);
		}
	};



	// Concept that checks if T is copyable at all, be it via .Copy(context), .Copy(resourceMap), .Copy() or default copy construction:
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
		static std::vector<T, Allocator> Copy(const std::vector<T, Allocator>& source, const CopyContext& context) requires CopyableProperty<T>
		{
			std::vector<T, Allocator> copy(std::allocator_traits<Allocator>::select_on_container_copy_construction(source.get_allocator()));
			copy.reserve(source.size());
			for (const T& element : source)
				copy.push_back(PropertyCopier<T>::Copy(element, context));
			return copy;
		}
	};



	// PropertyCopier specialization for std::array with recursive element copy:
	template<typename T, std::size_t N>
	class PropertyCopier<std::array<T, N>>
	{
	public: // Methods:
		static std::array<T, N> Copy(const std::array<T, N>& source, const CopyContext& context) requires CopyableProperty<T>
		{
			std::array<T, N> copy;
			for (std::size_t i = 0; i < N; i++)
				copy[i] = PropertyCopier<T>::Copy(source[i], context);
			return copy;
		}
	};



	// PropertyCopier specialization for std::optional:
	template<typename T>
	class PropertyCopier<std::optional<T>>
	{
	public: // Methods:
		static std::optional<T> Copy(const std::optional<T>& source, const CopyContext& context) requires CopyableProperty<T>
		{
			if (!source)
				return std::nullopt;
			return std::optional<T>(std::in_place, PropertyCopier<T>::Copy(*source, context));
		}
	};
}