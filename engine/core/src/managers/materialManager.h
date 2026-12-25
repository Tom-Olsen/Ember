#pragma once
#include "commonMaterialId.h"
#include "commonResourceAccessRights.h"
#include "deferredMaterial.h"
#include "emberCoreExport.h"
#include "forwardMaterial.h"
#include "gizmoMaterial.h"
#include "material.h"
#include "namedSlotMap.h"
#include "shadowMaterial.h"
#include <filesystem>
#include <memory>
#include <string>



// Forward declarations:
namespace emberAssetLoader
{
	struct MaterialAsset;
}
namespace emberBackendInterface
{
	class IMaterial;
}



namespace emberCore
{
	// Forward declarations:
	class Core;



	class EMBER_CORE_API MaterialManager
	{
		// Friends:
		friend class Core;
		friend class Renderer;

	private: // Structs:
		struct ManagedMaterial
		{
			emberCommon::ResourceAccessRights accessRights;
			std::unique_ptr<MaterialResource> pMaterial;
		};

	private: // Members:
		static bool s_isInitialized;
		static emberBackendInterface::IMaterial* s_pIErrorMaterial;
		static emberBackendInterface::IMaterial* s_pIErrorGizmoMaterial;
		static ShadowMaterial s_defaultShadowMaterial;
		static emberDataStructures::NamedSlotMap<emberCommon::MaterialId, ManagedMaterial> s_materialSlotMap;

	public: // Methods:
		// Asset loading:
		static void LoadMaterialAssets(const std::filesystem::path& directoryPath);

		// Management:
		// The manager takes ownership. Returns an empty handle if the material has no name or the name is taken.
		static GizmoMaterial AddMaterial(GizmoMaterialResource&& material);
		static ShadowMaterial AddMaterial(ShadowMaterialResource&& material);
		static DeferredMaterial AddMaterial(DeferredMaterialResource&& material);
		static ForwardMaterial AddMaterial(ForwardMaterialResource&& material);
		static void DeleteMaterial(const std::string& name);
		static void DeleteMaterial(Material material);

		// Getters:
		static Material TryGetMaterial(const std::string& name);
		static GizmoMaterial TryGetGizmoMaterial(const std::string& name);
		static ShadowMaterial TryGetShadowMaterial(const std::string& name);
		static ShadowMaterial GetDefaultShadowMaterial();
		static DeferredMaterial TryGetDeferredMaterial(const std::string& name);
		static ForwardMaterial TryGetForwardMaterial(const std::string& name);

		// Debugging:
		static void Print();

	private: // Methods:
		// Initialization/Cleanup:
		static void Init();
		static void Clear();

		// Creation:
		static void CreateMaterial(const emberAssetLoader::MaterialAsset& materialAsset);

		// Management:
		static MaterialResource* StoreMaterial(std::unique_ptr<MaterialResource> pMaterial, const emberCommon::ResourceAccessRights& accessRights);	// returns nullptr if the material has no name or the name is taken.
		static MaterialResource* FindMaterial(const std::string& name);
		static MaterialResource* FindAccessibleMaterial(const std::string& name);
		static std::unique_ptr<emberBackendInterface::IMaterial> TakeBackendMaterial(const std::string& name);	// removes the material and hands its backend material to the caller.

		// Delete all constructors:
		MaterialManager() = delete;
		MaterialManager(const MaterialManager&) = delete;
		MaterialManager& operator=(const MaterialManager&) = delete;
		MaterialManager(MaterialManager&&) = delete;
		MaterialManager& operator=(MaterialManager&&) = delete;
		~MaterialManager() = delete;
	};
}