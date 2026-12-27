#pragma once
#include "resourceMap.h"
#include "tripleBuffer.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>



namespace emberEcs
{
	// When copying a component that owns resources, the copy gets new resources instead of sharing the original ones.
	// The ResourceMapper finds the resources inside a component property and adds each source -> copy pair to the ResourceMap, e.g.:
	// Component A owns a std::vector<MeshResource> with 3 meshes. Its copy A' has a vector with 3 meshes too.
	// The ResourceMapper walks through both vectors and adds the pairs [0] -> [0]', [1] -> [1]', [2] -> [2]'.
	// It does not copy any resource content and only works on resources and on std::vector, std::array and std::optional of them.
	// Resources inside custom structs are not found and must be registered as their own property.

	// Single resource, e.g. MeshResource:
	// The container versions below unpack their elements and end up here.
	template<typename T>
	class ResourceMapper
	{
	public: // Members:
		// true for resources (MeshResource), false for anything else, including handles (Mesh).
		// Properties for which this is false never get mapped.
		static constexpr bool s_ownsResources = emberCore::ResourceType<T>;

	public: // Methods:
		static void Map(T& source, T& destination, emberCore::ResourceMap& resourceMap) requires s_ownsResources
		{
			resourceMap.Add(source, destination);
		}
	};




	// TripleBufferResource, which owns three buffers that have handles of their own:
	// Component A may hold a TripleBuffer<T> or only a BufferTyped<T> to one of the three buffers. Both must be redirected.
	template<typename T>
	class ResourceMapper<emberCore::TripleBufferResource<T>>
	{
	public: // Members:
		static constexpr bool s_ownsResources = true;

	public: // Methods:
		static void Map(emberCore::TripleBufferResource<T>& source, emberCore::TripleBufferResource<T>& destination, emberCore::ResourceMap& resourceMap)
		{
			resourceMap.Add(source, destination);
			for (uint32_t i = 0; i < emberCore::TripleBufferResource<T>::bufferCount; i++)
				resourceMap.Add(*source.GetBuffer(i).Get(), *destination.GetBuffer(i).Get());
		}
	};



	// std::vector of resources, or of other supported containers, e.g. std::vector<std::optional<MeshResource>>:
	template<typename T, typename Allocator>
	class ResourceMapper<std::vector<T, Allocator>>
	{
	public: // Members:
		static constexpr bool s_ownsResources = ResourceMapper<T>::s_ownsResources;	// a container owns resources if its elements do.

	public: // Methods:
		// Without Serializable() the vector is not copied and the destination is usually empty.
		// Fill it up with empty resources, so that handles to the source elements have something to point to in the copy.
		static void Map(std::vector<T, Allocator>& source, std::vector<T, Allocator>& destination, emberCore::ResourceMap& resourceMap) requires s_ownsResources
		{
			if (destination.size() < source.size())
				destination.resize(source.size());
			for (std::size_t i = 0; i < source.size(); i++)
				ResourceMapper<T>::Map(source[i], destination[i], resourceMap);
		}
	};



	// std::array of resources. Source and destination always have the same size, so there is nothing to fill up:
	template<typename T, std::size_t N>
	class ResourceMapper<std::array<T, N>>
	{
	public: // Members:
		static constexpr bool s_ownsResources = ResourceMapper<T>::s_ownsResources;	// a container owns resources if its elements do.

	public: // Methods:
		static void Map(std::array<T, N>& source, std::array<T, N>& destination, emberCore::ResourceMap& resourceMap) requires s_ownsResources
		{
			for (std::size_t i = 0; i < N; i++)
				ResourceMapper<T>::Map(source[i], destination[i], resourceMap);
		}
	};



	// std::optional resource:
	template<typename T>
	class ResourceMapper<std::optional<T>>
	{
	public: // Members:
		static constexpr bool s_ownsResources = ResourceMapper<T>::s_ownsResources;	// a container owns resources if its elements do.

	public: // Methods:
		// No source value means there is nothing to map.
		// If only the destination value is missing, add an empty resource for the same reason as in the std::vector version.
		static void Map(std::optional<T>& source, std::optional<T>& destination, emberCore::ResourceMap& resourceMap) requires s_ownsResources
		{
			if (!source.has_value())
				return;
			if (!destination.has_value())
				destination.emplace();
			ResourceMapper<T>::Map(*source, *destination, resourceMap);
		}
	};
}