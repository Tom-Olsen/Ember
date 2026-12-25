#pragma once
#include "commonAssetId.h"
#include "mesh.h"
#include <filesystem>
#include <string>
#include <unordered_map>



namespace emberCore
{
	// Each environment owns its assets in a separate library.
	// Assets are stored by persistent id. Each asset requires a name that is unique within its resource family.
	class AssetLibrary
	{
		// Friends:
		friend class MeshResource;

	private: // Members:
		std::unordered_map<emberCommon::AssetId, MeshResource> m_meshes;
		std::unordered_map<std::string, emberCommon::AssetId> m_meshNames;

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
		void LoadMeshAssets(const std::filesystem::path& directoryPath);

		// Meshes:
		Mesh AddMesh(MeshResource&& mesh);	// the library takes ownership. Returns an empty handle if the mesh has no name or the name is taken.
		Mesh GetMesh(const std::string& name);
		Mesh GetMesh(const emberCommon::AssetId& id);
		void DeleteMesh(Mesh mesh);

		// Cleanup:
		void Clear();

		// Debugging:
		void Print() const;

	private: // Methods:
		// Meshes:
		Mesh AddMesh(const emberCommon::AssetId& id, MeshResource&& mesh);
		void RenameMesh(MeshResource& mesh, const std::string& name);
	};
}