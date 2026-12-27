#pragma once
#include "resourceHandle.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>



namespace emberCore
{
	// Concept: Only allow Resources in the ResourceMap:
	// MeshResource, MaterialResource, TextureResource, BufferResource, ComputeShaderResource, TripleBufferResource<T>,
	// and their derivatives.
	template<typename T>
	concept ResourceType = requires { typename T::ResourceFamily; };



	// When copying one or more entities, any reference to resources within the copied group
	// gets redirected to stay within the copied group, e.g.:
	// Copying an entity E with two components A, B where A holds a Mesh that references a MeshResource in B.
	// The copied entity E' then has the Mesh of A' point to the MeshResource of B'.
	// The ResourceMap stores which resource was copied to which, and looks up the copy for a given handle.
	class ResourceMap
	{
	private: // Structs:
		// Struct that can represent a handle to any resource family:
		struct Key
		{
			std::type_index family;
			uint32_t index;
			uint32_t generation;
			bool operator==(const Key& other) const = default;
		};
		struct KeyHash
		{
			std::size_t operator()(const Key& key) const noexcept
			{
				std::size_t handleHash = std::hash<uint64_t>{}((static_cast<uint64_t>(key.generation) << 32) | key.index);
				return handleHash ^ (key.family.hash_code() << 1);
			}
		};

	private: // Members:
		std::unordered_map<Key, Key, KeyHash> m_sourceToCopyMap;

	public: // Methods:
		// Setters:
		template<ResourceType T>
		void Add(T& source, T& copy)
		{
			m_sourceToCopyMap.insert_or_assign(ToKey(ResourceHandle<T>(source)), ToKey(ResourceHandle<T>(copy)));
		}

		// Lookup:
		// Returns an empty handle if the source was not copied.
		template<typename T>
		ResourceHandle<T> FindCopy(ResourceHandle<T> source) const
		{
			const auto it = m_sourceToCopyMap.find(ToKey(source));
			return it != m_sourceToCopyMap.end() ? ResourceHandle<T>(it->second.index, it->second.generation) : ResourceHandle<T>();
		}
		// Returns the copy if there is one. Otherwise keeps live handles and clears expired ones.
		template<typename T>
		ResourceHandle<T> Remap(ResourceHandle<T> source) const
		{
			const ResourceHandle<T> copy = FindCopy(source);
			if (copy == ResourceHandle<T>())
				return source.IsValid() ? source : ResourceHandle<T>();
			return copy;
		}

	private: // Methods:
		// Conversion:
		template<typename T>
		static Key ToKey(ResourceHandle<T> handle)
		{
			// Handles to base and derived types of the same resource share one key:
			return { typeid(typename T::ResourceFamily), handle.m_index, handle.m_generation };
		}
	};
}