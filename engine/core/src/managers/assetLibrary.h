#pragma once
#include "commonAssetId.h"
#include "commonResourceAccessRights.h"
#include "computeShader.h"
#include "mesh.h"
#include "resourceHandleFwd.h"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>



// Forward declarations:
namespace emberAssetLoader
{
	struct ComputeShaderAsset;
	struct MaterialAsset;
	struct MeshAsset;
	struct TextureAsset;
}
namespace emberBackendInterface
{
	class IComputeShader;
	class IMaterial;
}



namespace emberCore
{
	// Each environment owns its assets in a separate library.
	// Assets are stored by persistent id. Each asset requires a name that is unique within its resource family.
	class AssetLibrary
	{
		// Friends:
		friend class MeshResource;
		friend class TextureResource;

	private: // Structs:
		struct MaterialEntry
		{
			emberCommon::ResourceAccessRights accessRights;
			std::unique_ptr<MaterialResource> pMaterial;	// ptr as MaterialResource can be a derived class. Prevents slicing.
		};
		struct ComputeShaderEntry
		{
			emberCommon::ResourceAccessRights accessRights;
			ComputeShaderResource computeShader;
		};

	private: // Members:
		std::unordered_map<emberCommon::AssetId, MeshResource> m_meshes;
		std::unordered_map<std::string, emberCommon::AssetId> m_meshNames;
		std::unordered_map<emberCommon::AssetId, std::unique_ptr<TextureResource>> m_textures;
		std::unordered_map<std::string, emberCommon::AssetId> m_textureNames;
		std::unordered_map<emberCommon::AssetId, MaterialEntry> m_materials;
		std::unordered_map<std::string, emberCommon::AssetId> m_materialNames;
		Material m_errorMaterial;
		GizmoMaterial m_errorGizmoMaterial;
		ShadowMaterial m_defaultShadowMaterial;
		std::unordered_map<emberCommon::AssetId, ComputeShaderEntry> m_computeShaders;
		std::unordered_map<std::string, emberCommon::AssetId> m_computeShaderNames;

	public: // Methods:
		// Constructor/Destructor:
		AssetLibrary();
		~AssetLibrary();

		// Non-copyable:
		AssetLibrary(const AssetLibrary&) = delete;
		AssetLibrary& operator=(const AssetLibrary&) = delete;
		
		// Non-Movable:
		AssetLibrary(AssetLibrary&&) = delete;
		AssetLibrary& operator=(AssetLibrary&&) = delete;

		// Asset loading:
		void LoadDefaultMeshes();
		void LoadDefaultTextures();
		void LoadDefaultMaterials();
		void LoadDefaultComputeShaders();
		void LoadMeshAssets(const std::filesystem::path& directoryPath);
		void LoadTextureAssets(const std::filesystem::path& directoryPath);
		void LoadMaterialAssets(const std::filesystem::path& directoryPath);
		void LoadComputeShaderAssets(const std::filesystem::path& directoryPath);

		// Meshes:
		Mesh AddMesh(MeshResource&& mesh);	// the library takes ownership. Returns an empty handle if the mesh has no name or the name is taken.
		Mesh GetMesh(const std::string& name);
		Mesh GetMesh(const emberCommon::AssetId& id);
		void DeleteMesh(Mesh mesh);

		// Textures:
		Texture2d AddTexture(Texture2dResource&& texture);		// the library takes ownership. Returns an empty handle if the texture has no name or the name is taken.
		Texture3d AddTexture(Texture3dResource&& texture);		// the library takes ownership. Returns an empty handle if the texture has no name or the name is taken.
		TextureCube AddTexture(TextureCubeResource&& texture);// the library takes ownership. Returns an empty handle if the texture has no name or the name is taken.
		Texture GetTexture(const std::string& name);
		template<typename T>
		T GetTexture(const std::string& name);	// T is Texture2d, Texture3d or TextureCube. Returns an empty handle if the type does not match.
		Texture GetTexture(const emberCommon::AssetId& id);
		void DeleteTexture(Texture texture);

		// Materials:
		GizmoMaterial AddMaterial(GizmoMaterialResource&& material);		// the library takes ownership. Returns an empty handle if the material is uninitialized, has no name or the name is taken.
		ShadowMaterial AddMaterial(ShadowMaterialResource&& material);		// the library takes ownership. Returns an empty handle if the material is uninitialized, has no name or the name is taken.
		DeferredMaterial AddMaterial(DeferredMaterialResource&& material);	// the library takes ownership. Returns an empty handle if the material is uninitialized, has no name or the name is taken.
		ForwardMaterial AddMaterial(ForwardMaterialResource&& material);	// the library takes ownership. Returns an empty handle if the material is uninitialized, has no name or the name is taken.
		Material GetMaterial(const std::string& name);
		template<typename T>
		T GetMaterial(const std::string& name);	// T is GizmoMaterial, ShadowMaterial, DeferredMaterial or ForwardMaterial. Returns an empty handle if the type does not match.
		Material GetMaterial(const emberCommon::AssetId& id);
		Material GetErrorMaterial() const;
		GizmoMaterial GetErrorGizmoMaterial() const;
		ShadowMaterial GetDefaultShadowMaterial() const;
		void DeleteMaterial(Material material);	// materials that are not deletable are kept.
		std::unique_ptr<emberBackendInterface::IMaterial> ExtractBackendMaterial(const std::string& name);	// removes a material from the library and returns its backend material. Used for materials that the backend owns, e.g. "present".

		// Compute shaders:
		ComputeShader GetComputeShader(const std::string& name);
		ComputeShader GetComputeShader(const emberCommon::AssetId& id);
		void DeleteComputeShader(ComputeShader computeShader);	// compute shaders that are not deletable are kept.
		std::unique_ptr<emberBackendInterface::IComputeShader> ExtractBackendComputeShader(const std::string& name);	// removes a compute shader from the library and returns its backend compute shader. Used for compute shaders that the backend owns, e.g. "gammaCorrection".

		// Cleanup:
		void Clear();

		// Debugging:
		void Print() const;

	private: // Methods:
		// Meshes:
		Mesh AddMesh(const emberCommon::AssetId& id, MeshResource&& mesh);
		void AddMeshAsset(const emberAssetLoader::MeshAsset& meshAsset);
		void RenameMesh(MeshResource& mesh, const std::string& name);

		// Textures:
		template<typename Resource>
		ResourceHandle<Resource> AddTexture(const emberCommon::AssetId& id, Resource&& texture);
		void AddTextureAsset(const emberAssetLoader::TextureAsset& textureAsset);
		void RenameTexture(TextureResource& texture, const std::string& name);

		// Materials:
		template<typename Resource>
		ResourceHandle<Resource> AddMaterial(const emberCommon::AssetId& id, Resource&& material, const emberCommon::ResourceAccessRights& accessRights);
		void AddMaterialAsset(const emberAssetLoader::MaterialAsset& materialAsset);

		// Compute shaders:
		ComputeShader AddComputeShader(const emberCommon::AssetId& id, ComputeShaderResource&& computeShader, const emberCommon::ResourceAccessRights& accessRights);
		void AddComputeShaderAsset(const emberAssetLoader::ComputeShaderAsset& computeShaderAsset);
		ComputeShader CopyComputeShader(const AssetLibrary& sourceLibrary, const emberCommon::AssetId& id);
	};
}