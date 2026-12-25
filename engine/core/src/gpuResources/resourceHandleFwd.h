#pragma once



// Lightweight declarations of all resource handles for headers that only name them.
// Each handle is defined next to its resource, e.g. Mesh and MeshResource in mesh.h. Include that header to use it.
namespace emberCore
{
	// Forward declarations:
	template<typename T>
	class ResourceHandle;
	class BufferResource;
	template<typename T>
	class BufferTypedResource;
	class ComputeShaderResource;
	class DeferredMaterialResource;
	class ForwardMaterialResource;
	class GizmoMaterialResource;
	class InstanceBufferResource;
	class MaterialResource;
	class MeshResource;
	class ShadowMaterialResource;
	class Texture2dResource;
	class Texture3dResource;
	class TextureCubeResource;
	class TextureResource;
	template<typename T>
	class TripleBufferResource;



	// Handles:
	using Buffer = ResourceHandle<BufferResource>;
	template<typename T>
	using BufferTyped = ResourceHandle<BufferTypedResource<T>>;
	using ComputeShader = ResourceHandle<ComputeShaderResource>;
	using DeferredMaterial = ResourceHandle<DeferredMaterialResource>;
	using ForwardMaterial = ResourceHandle<ForwardMaterialResource>;
	using GizmoMaterial = ResourceHandle<GizmoMaterialResource>;
	using InstanceBuffer = ResourceHandle<InstanceBufferResource>;
	using Material = ResourceHandle<MaterialResource>;
	using Mesh = ResourceHandle<MeshResource>;
	using ShadowMaterial = ResourceHandle<ShadowMaterialResource>;
	using Texture = ResourceHandle<TextureResource>;
	using Texture2d = ResourceHandle<Texture2dResource>;
	using Texture3d = ResourceHandle<Texture3dResource>;
	using TextureCube = ResourceHandle<TextureCubeResource>;
	template<typename T>
	using TripleBuffer = ResourceHandle<TripleBufferResource<T>>;
}