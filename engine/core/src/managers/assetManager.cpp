#include "assetManager.h"
#include "assetLibrary.h"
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



	// Meshes:
	void AssetManager::AddMesh(MeshResource&& mesh)
	{
		s_activeLibrary.AddMesh(std::move(mesh));
	}
	Mesh AssetManager::GetMesh(const std::string& name)
	{
		return s_activeLibrary.GetMesh(name);
	}
	void AssetManager::DeleteMesh(const std::string& name)
	{
		s_activeLibrary.DeleteMesh(name);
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
		s_isInitialized = true;
	}
	void AssetManager::Clear()
	{
		s_activeLibrary = AssetLibrary();
		s_isInitialized = false;
	}
}