#pragma once
#include "mesh.h"
#include <filesystem>
#include <string>
#include <unordered_map>



namespace emberCore
{
	// Each environment owns its named resources in a separate library.
	class AssetLibrary
	{
	private: // Members:
		std::unordered_map<std::string, MeshResource> m_meshes;

	public: // Methods:
		// Asset loading:
		void LoadDefaultMeshes();
		void LoadMeshAssets(const std::filesystem::path& directoryPath);

		// Meshes:
		void AddMesh(MeshResource&& mesh);
		Mesh GetMesh(const std::string& name);
		void DeleteMesh(const std::string& name);

		// Debugging:
		void Print() const;
	};
}