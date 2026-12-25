#include "assetManager.h"
#include "assetLibrary.h"
#include "texture2d.h"
#include "texture3d.h"
#include "textureCube.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{
	// Static members:
	bool AssetManager::s_isInitialized = false;
	AssetLibrary AssetManager::s_activeLibrary;



	// Public Methods:
	// Asset loading:
	void AssetManager::LoadMeshAssets(const std::filesystem::path& directoryPath)
	{
		if (!s_isInitialized)
			throw std::runtime_error("AssetManager::LoadMeshAssets(...) failed. Asset manager is not initialized.");
		s_activeLibrary.LoadMeshAssets(directoryPath);
	}
	void AssetManager::LoadTextureAssets(const std::filesystem::path& directoryPath)
	{
		if (!s_isInitialized)
			throw std::runtime_error("AssetManager::LoadTextureAssets(...) failed. Asset manager is not initialized.");
		s_activeLibrary.LoadTextureAssets(directoryPath);
	}



	// Meshes:
	Mesh AssetManager::AddMesh(MeshResource&& mesh)
	{
		return s_activeLibrary.AddMesh(std::move(mesh));
	}
	Mesh AssetManager::GetMesh(const std::string& name)
	{
		return s_activeLibrary.GetMesh(name);
	}
	Mesh AssetManager::GetMesh(const emberCommon::AssetId& id)
	{
		return s_activeLibrary.GetMesh(id);
	}
	void AssetManager::DeleteMesh(Mesh mesh)
	{
		s_activeLibrary.DeleteMesh(mesh);
	}



	// Textures:
	Texture2d AssetManager::AddTexture(Texture2dResource&& texture)
	{
		return s_activeLibrary.AddTexture(std::move(texture));
	}
	Texture3d AssetManager::AddTexture(Texture3dResource&& texture)
	{
		return s_activeLibrary.AddTexture(std::move(texture));
	}
	TextureCube AssetManager::AddTexture(TextureCubeResource&& texture)
	{
		return s_activeLibrary.AddTexture(std::move(texture));
	}
	Texture AssetManager::GetTexture(const std::string& name)
	{
		return s_activeLibrary.GetTexture(name);
	}
	template<typename T>
	T AssetManager::GetTexture(const std::string& name)
	{
		return s_activeLibrary.GetTexture<T>(name);
	}
	Texture AssetManager::GetTexture(const emberCommon::AssetId& id)
	{
		return s_activeLibrary.GetTexture(id);
	}
	void AssetManager::DeleteTexture(Texture texture)
	{
		s_activeLibrary.DeleteTexture(texture);
	}



	// Debugging:
	void AssetManager::Print()
	{
		s_activeLibrary.Print();
	}



	// Private Methods:
	// Initialization/Cleanup:
	void AssetManager::Init()
	{
		if (s_isInitialized)
			return;

		s_activeLibrary.LoadDefaultMeshes();
		s_activeLibrary.LoadDefaultTextures();
		s_isInitialized = true;
	}
	void AssetManager::Clear()
	{
		s_activeLibrary.Clear();
		s_isInitialized = false;
	}



	// Explicit template instantiations:
	template EMBER_CORE_API Texture2d AssetManager::GetTexture<Texture2d>(const std::string& name);
	template EMBER_CORE_API Texture3d AssetManager::GetTexture<Texture3d>(const std::string& name);
	template EMBER_CORE_API TextureCube AssetManager::GetTexture<TextureCube>(const std::string& name);
}