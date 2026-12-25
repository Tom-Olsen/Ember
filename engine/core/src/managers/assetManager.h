#pragma once
#include "commonAssetId.h"
#include "emberCoreExport.h"
#include "mesh.h"
#include "resourceHandleFwd.h"
#include <filesystem>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class Core;



	class EMBER_CORE_API AssetManager
	{
		// Friends:
		friend class Core;

	private: // Members:
		static bool s_isInitialized;
		static AssetLibrary s_activeLibrary;

	public: // Methods:
		// Asset loading:
		static void LoadMeshAssets(const std::filesystem::path& directoryPath);
		static void LoadTextureAssets(const std::filesystem::path& directoryPath);
		static void LoadMaterialAssets(const std::filesystem::path& directoryPath);
		static void LoadComputeShaderAssets(const std::filesystem::path& directoryPath);

		// Meshes:
		static Mesh AddMesh(MeshResource&& mesh);
		static Mesh GetMesh(const std::string& name);
		static Mesh GetMesh(const emberCommon::AssetId& id);
		static void DeleteMesh(Mesh mesh);

		// Textures:
		static Texture2d AddTexture(Texture2dResource&& texture);
		static Texture3d AddTexture(Texture3dResource&& texture);
		static TextureCube AddTexture(TextureCubeResource&& texture);
		static Texture GetTexture(const std::string& name);
		template<typename T>
		static T GetTexture(const std::string& name);
		static Texture GetTexture(const emberCommon::AssetId& id);
		static void DeleteTexture(Texture texture);

		// Materials:
		static GizmoMaterial AddMaterial(GizmoMaterialResource&& material);
		static ShadowMaterial AddMaterial(ShadowMaterialResource&& material);
		static DeferredMaterial AddMaterial(DeferredMaterialResource&& material);
		static ForwardMaterial AddMaterial(ForwardMaterialResource&& material);
		static Material GetMaterial(const std::string& name);
		template<typename T>
		static T GetMaterial(const std::string& name);
		static Material GetMaterial(const emberCommon::AssetId& id);
		static Material GetErrorMaterial();
		static GizmoMaterial GetErrorGizmoMaterial();
		static ShadowMaterial GetDefaultShadowMaterial();
		static void DeleteMaterial(Material material);

		// Compute shaders:
		static ComputeShader GetComputeShader(const std::string& name);
		static ComputeShader GetComputeShader(const emberCommon::AssetId& id);
		static void DeleteComputeShader(ComputeShader computeShader);

		// Debugging:
		static void Print();

	private: // Methods:
		// Initialization/Cleanup:
		static void Init();
		static void Clear();

		// Delete all constructors:
		AssetManager() = delete;
		AssetManager(const AssetManager&) = delete;
		AssetManager& operator=(const AssetManager&) = delete;
		AssetManager(AssetManager&&) = delete;
		AssetManager& operator=(AssetManager&&) = delete;
		~AssetManager() = delete;
	};
}