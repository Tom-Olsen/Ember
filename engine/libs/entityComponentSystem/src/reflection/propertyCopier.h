#pragma once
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
		// Check if T provides a T Copy() const method:
		static constexpr bool s_hasCopy = requires(const T& value) { { value.Copy() } -> std::same_as<T>; };

	public: // Methods:
		static T Copy(const T& source) requires (s_hasCopy || std::is_copy_constructible_v<T>);
	};



	// Concept that checks if T is copyable at all, be it via .Copy() or default copy construction:
	template<typename T>
	concept CopyableProperty = requires(const T& value)
	{
		{ PropertyCopier<T>::Copy(value) } -> std::same_as<T>;
	};



	// PropertyCopier specialization for std::vector with recursive element copy:
	template<typename T, typename Allocator>
	class PropertyCopier<std::vector<T, Allocator>>
	{
	public: // Methods:
		static std::vector<T, Allocator> Copy(const std::vector<T, Allocator>& source) requires CopyableProperty<T>;
	};



	// PropertyCopier specialization for std::array with recursive element copy:
	template<typename T, std::size_t N>
	class PropertyCopier<std::array<T, N>>
	{
	public: // Methods:
		static std::array<T, N> Copy(const std::array<T, N>& source) requires CopyableProperty<T>;
	};



	// PropertyCopier specialization for std::optional:
	template<typename T>
	class PropertyCopier<std::optional<T>>
	{
	public: // Methods:
		static std::optional<T> Copy(const std::optional<T>& source) requires CopyableProperty<T>;
	};
}
#include "propertyCopier.inl"