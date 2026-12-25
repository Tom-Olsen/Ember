#pragma once
#include "emberCoreExport.h"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>



namespace emberCore
{
    // Forward declarations:
    class MeshResource;



    /// <summary>
    /// Owns the named MeshResource objects loaded or added to the manager.
    /// Each MeshResource owns its backend IMesh.
    /// </summary>
    class EMBER_CORE_API MeshManager
    {
    private: // Members
        static bool s_isInitialized;
        static std::unordered_map<std::string, std::unique_ptr<MeshResource>> s_meshes;

    public: // Methods
        // Initialization/Cleanup:
        static void Init();
        //static void UnloadAllMeshes();    // ember::ToDo: not sure if this is needed
        static void Clear();

        // Asset loading:
        static void LoadMeshAssets(const std::filesystem::path& directoryPath);

        // Add/Get/Delete:
        static void AddMesh(MeshResource&& mesh);  // must be called as AddMesh(std::move(mesh)). Leaves input mesh empty.
        static MeshResource& GetMesh(const std::string& name);
        static MeshResource* TryGetMesh(const std::string& name);
        static void DeleteMesh(const std::string& name);

        // Debugging:
        static void Print();

    private: // Methods
        // Delete all constructors:
        MeshManager() = delete;
        MeshManager(const MeshManager&) = delete;
        MeshManager& operator=(const MeshManager&) = delete;
        MeshManager(MeshManager&&) = delete;
        MeshManager& operator=(MeshManager&&) = delete;
        ~MeshManager() = delete;
    };
}