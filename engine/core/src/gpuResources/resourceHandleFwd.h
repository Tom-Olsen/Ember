#pragma once



// Lightweight declarations of all resource handles for headers that only name them.
// Each handle is defined next to its resource, e.g. Mesh and MeshResource in mesh.h. Include that header to use it.
namespace emberCore
{
	// Forward declarations:
	template<typename T>
	class ResourceHandle;
	class MeshResource;
	class Texture2dResource;
	class Texture3dResource;
	class TextureCubeResource;
	class TextureResource;



	// Handles:
	using Mesh = ResourceHandle<MeshResource>;
	using Texture = ResourceHandle<TextureResource>;
	using Texture2d = ResourceHandle<Texture2dResource>;
	using Texture3d = ResourceHandle<Texture3dResource>;
	using TextureCube = ResourceHandle<TextureCubeResource>;
}