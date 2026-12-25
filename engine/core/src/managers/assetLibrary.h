#pragma once
#include "commonAssetId.h"
#include "mesh.h"
#include "resourceHandleFwd.h"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>



// Forward declarations:
namespace emberAssetLoader
{
	struct MeshAsset;
	struct TextureAsset;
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

	private: // Members:
		std::unordered_map<emberCommon::AssetId, MeshResource> m_meshes;
		std::unordered_map<std::string, emberCommon::AssetId> m_meshNames;
		std::unordered_map<emberCommon::AssetId, std::unique_ptr<TextureResource>> m_textures;
		std::unordered_map<std::string, emberCommon::AssetId> m_textureNames;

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
		void LoadMeshAssets(const std::filesystem::path& directoryPath);
		void LoadTextureAssets(const std::filesystem::path& directoryPath);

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
	};
}