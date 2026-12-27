#pragma once
#include "propertyCopier.h"
#include <memory>
#include <utility>



namespace emberEcs
{
	// Public Methods:
	template<typename T>
	inline T PropertyCopier<T>::Copy(const T& source, const CopyContext& context) requires (s_hasContextCopy || s_hasCopy || std::is_copy_constructible_v<T>)
	{
		if constexpr (s_hasContextCopy)
			return source.Copy(context);
		else if constexpr (s_hasCopy)
			return source.Copy();
		else
			return source;
	}



	// ECS handles:
	inline EntityHandle PropertyCopier<EntityHandle>::Copy(EntityHandle source, const CopyContext& context)
	{
		return context.Remap(source);
	}
	template<typename T>
	inline ComponentHandle<T> PropertyCopier<ComponentHandle<T>>::Copy(ComponentHandle<T> source, const CopyContext& context)
	{
		return context.Remap(source);
	}



	// Resource handles:
	template<typename T>
	inline emberCore::ResourceHandle<T> PropertyCopier<emberCore::ResourceHandle<T>>::Copy(emberCore::ResourceHandle<T> source, const CopyContext& context)
	{
		return context.Remap(source);
	}



	// PropertyCopier specialization for std::vector with recursive element copy:
	template<typename T, typename Allocator>
	inline std::vector<T, Allocator> PropertyCopier<std::vector<T, Allocator>>::Copy(const std::vector<T, Allocator>& source, const CopyContext& context) requires CopyableProperty<T>
	{
		std::vector<T, Allocator> copy(std::allocator_traits<Allocator>::select_on_container_copy_construction(source.get_allocator()));
		copy.reserve(source.size());
		for (const T& element : source)
			copy.push_back(PropertyCopier<T>::Copy(element, context));
		return copy;
	}



	// PropertyCopier specialization for std::array with recursive element copy:
	template<typename T, std::size_t N>
	inline std::array<T, N> PropertyCopier<std::array<T, N>>::Copy(const std::array<T, N>& source, const CopyContext& context) requires CopyableProperty<T>
	{
		std::array<T, N> copy;
		for (std::size_t i = 0; i < N; i++)
			copy[i] = PropertyCopier<T>::Copy(source[i], context);
		return copy;
	}



	// PropertyCopier specialization for std::optional:
	template<typename T>
	inline std::optional<T> PropertyCopier<std::optional<T>>::Copy(const std::optional<T>& source, const CopyContext& context) requires CopyableProperty<T>
	{
		if (!source)
			return std::nullopt;
		return std::optional<T>(std::in_place, PropertyCopier<T>::Copy(*source, context));
	}
}