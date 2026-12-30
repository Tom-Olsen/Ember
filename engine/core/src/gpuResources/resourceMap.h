#pragma once
#include "buffer.h"
#include "iDescriptorSetBinding.h"
#include "logger.h"
#include "material.h"
#include "resourceHandle.h"
#include "texture.h"
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <vector>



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
		std::unordered_map<Texture, Texture> m_textures;			// source to copy, used by RemapBindings().
		std::unordered_map<Buffer, Buffer> m_buffers;				// source to copy, used by RemapBindings().
		std::vector<Material> m_materialCopies;						// used by RemapMaterials().
		std::unordered_map<Key, std::string, KeyHash> m_missing;	// source resources the copy does not have -> name of the owning property.

	public: // Methods:
		// Setters:
		template<ResourceType T>
		void Add(T& source, T& copy)
		{
			m_sourceToCopyMap.insert_or_assign(ToKey(ResourceHandle<T>(source)), ToKey(ResourceHandle<T>(copy)));
			if constexpr (std::same_as<typename T::ResourceFamily, TextureResource>)
				m_textures.insert_or_assign(ResourceHandle<T>(source), ResourceHandle<T>(copy));
			else if constexpr (std::same_as<typename T::ResourceFamily, BufferResource>)
				m_buffers.insert_or_assign(ResourceHandle<T>(source), ResourceHandle<T>(copy));
			else if constexpr (std::same_as<typename T::ResourceFamily, MaterialResource>)
				m_materialCopies.push_back(ResourceHandle<T>(copy));
		}

		// A source resource without a counterpart in the copy. Handles to it get cleared and its bindings fall back to the default.
		template<ResourceType T>
		void AddMissing(T& source, const std::string& ownerName)
		{
			m_missing.insert_or_assign(ToKey(ResourceHandle<T>(source)), ownerName);
			if constexpr (std::same_as<typename T::ResourceFamily, TextureResource>)
				m_textures.insert_or_assign(ResourceHandle<T>(source), Texture());
			else if constexpr (std::same_as<typename T::ResourceFamily, BufferResource>)
				m_buffers.insert_or_assign(ResourceHandle<T>(source), Buffer());
		}

		// Lookup:
		// Returns an empty handle if the source was not copied.
		template<typename T>
		ResourceHandle<T> FindCopy(ResourceHandle<T> source) const
		{
			const auto it = m_sourceToCopyMap.find(ToKey(source));
			return it != m_sourceToCopyMap.end() ? ResourceHandle<T>(it->second.index, it->second.generation) : ResourceHandle<T>();
		}
		// Returns the copy if there is one. Clears handles to missing and expired resources and keeps all others.
		template<typename T>
		ResourceHandle<T> Remap(ResourceHandle<T> source) const
		{
			const auto missing = m_missing.find(ToKey(source));
			if (missing != m_missing.end())
			{
				LOG_WARN("Cleared a handle to a resource of '{}', which the copy does not have. Mark the property Serializable() to keep it.", missing->second);
				return ResourceHandle<T>();
			}
			const ResourceHandle<T> copy = FindCopy(source);
			if (copy == ResourceHandle<T>())
				return source.IsValid() ? source : ResourceHandle<T>();
			return copy;
		}

		// Material resources:
		// Redirects the shadow material handle and bindings of all copied MaterialResources. Call once all resources are added.
		void RemapMaterials() const
		{
			for (Material material : m_materialCopies)
				if (material.IsValid())
					material->RemapReferences(*this);
		}

		// Shader bindings:
		// Redirects bound textures and buffers to their copies. If a copy is empty its binding falls back to the default.
		// Bindings only know the backend resources, so these are looked up here.
		void RemapBindings(emberBackendInterface::IDescriptorSetBinding& descriptorSetBinding) const
		{
			std::unordered_map<emberBackendInterface::ITexture*, emberBackendInterface::ITexture*> textureReplacements;
			for (const auto& [source, copy] : m_textures)
				if (source.IsValidAndNotEmpty())	// empty resources cannot be bound.
					textureReplacements.emplace(source->GetInterfaceHandle(), copy.IsValidAndNotEmpty() ? copy->GetInterfaceHandle() : nullptr);
			if (!textureReplacements.empty())
				descriptorSetBinding.ReplaceTextures(textureReplacements);

			std::unordered_map<emberBackendInterface::IBuffer*, emberBackendInterface::IBuffer*> bufferReplacements;
			for (const auto& [source, copy] : m_buffers)
				if (source.IsValidAndNotEmpty())	// empty resources cannot be bound.
					bufferReplacements.emplace(source->GetInterfaceHandle(), copy.IsValidAndNotEmpty() ? copy->GetInterfaceHandle() : nullptr);
			if (!bufferReplacements.empty())
				descriptorSetBinding.ReplaceBuffers(bufferReplacements);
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