#include "materialManager.h"
#include "commonMaterialCreateInfo.h"
#include "defaultGpuResources.h"
#include "gpuResourceFactory.h"
#include "iMaterial.h"
#include "iMaterialShader.h"
#include "logger.h"
#include "materialAsset.h"
#include "materialAssetLoader.h"
#include "materialShader.h"
#include "materialShaderManager.h"
#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>



namespace emberCore
{
	// Static members:
	bool MaterialManager::s_isInitialized = false;
	emberBackendInterface::IMaterial* MaterialManager::s_pIErrorMaterial = nullptr;
	emberBackendInterface::IMaterial* MaterialManager::s_pIErrorGizmoMaterial = nullptr;
	ShadowMaterial MaterialManager::s_defaultShadowMaterial;
	emberDataStructures::NamedSlotMap<emberCommon::MaterialId, MaterialManager::ManagedMaterial> MaterialManager::s_materialSlotMap;



	// Public Methods:
	// Asset loading:
	void MaterialManager::LoadMaterialAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!GpuResourceFactory::s_isInitialized)
			throw std::runtime_error("MaterialManager::LoadMaterialAssets(...) failed. Material manager is not initialized.");
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("MaterialManager::LoadMaterialAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(".materialAsset.json"))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Load material assets:
		std::vector<emberAssetLoader::MaterialAsset> materialAssets;
		materialAssets.reserve(assetPaths.size());
		for (const std::filesystem::path& assetPath : assetPaths)
			materialAssets.push_back(emberAssetLoader::MaterialAssetLoader::Load(assetPath));

		// Create materials:
		for (const emberAssetLoader::MaterialAsset& materialAsset : materialAssets)
			CreateMaterial(materialAsset);
	}



	// Management:
	GizmoMaterial MaterialManager::AddMaterial(GizmoMaterialResource&& material)
	{
		MaterialResource* pMaterial = StoreMaterial(std::make_unique<GizmoMaterialResource>(std::move(material)), { true, true, true });
		return pMaterial != nullptr ? GizmoMaterial(static_cast<GizmoMaterialResource&>(*pMaterial)) : GizmoMaterial();
	}
	ShadowMaterial MaterialManager::AddMaterial(ShadowMaterialResource&& material)
	{
		MaterialResource* pMaterial = StoreMaterial(std::make_unique<ShadowMaterialResource>(std::move(material)), { true, true, true });
		return pMaterial != nullptr ? ShadowMaterial(static_cast<ShadowMaterialResource&>(*pMaterial)) : ShadowMaterial();
	}
	DeferredMaterial MaterialManager::AddMaterial(DeferredMaterialResource&& material)
	{
		MaterialResource* pMaterial = StoreMaterial(std::make_unique<DeferredMaterialResource>(std::move(material)), { true, true, true });
		return pMaterial != nullptr ? DeferredMaterial(static_cast<DeferredMaterialResource&>(*pMaterial)) : DeferredMaterial();
	}
	ForwardMaterial MaterialManager::AddMaterial(ForwardMaterialResource&& material)
	{
		MaterialResource* pMaterial = StoreMaterial(std::make_unique<ForwardMaterialResource>(std::move(material)), { true, true, true });
		return pMaterial != nullptr ? ForwardMaterial(static_cast<ForwardMaterialResource&>(*pMaterial)) : ForwardMaterial();
	}
	void MaterialManager::DeleteMaterial(const std::string& name)
	{
		MaterialResource* pMaterial = FindAccessibleMaterial(name);
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::DeleteMaterial(...) failed. Material '{}' not found or inaccessible.", name);
			return;
		}
		DeleteMaterial(*pMaterial);
	}
	void MaterialManager::DeleteMaterial(Material material)
	{
		const MaterialResource* pMaterial = material.Get();
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::DeleteMaterial(...) failed. Material is empty or expired.");
			return;
		}

		// Materials owned elsewhere may share their name with a managed material:
		emberCommon::MaterialId materialId = s_materialSlotMap.Find(pMaterial->GetName());
		const ManagedMaterial* pManagedMaterial = s_materialSlotMap.TryGetValue(materialId);
		if (pManagedMaterial == nullptr || pManagedMaterial->pMaterial.get() != pMaterial)
		{
			LOG_WARN("MaterialManager::DeleteMaterial(...) failed. Material '{}' is not owned by the material manager.", pMaterial->GetName());
			return;
		}
		if (!pManagedMaterial->accessRights.isDeletable)
		{
			LOG_WARN("MaterialManager::DeleteMaterial(...) failed. Material '{}' is pinned until shutdown.", pMaterial->GetName());
			return;
		}
		s_materialSlotMap.Remove(materialId);
	}



	// Getters:
	Material MaterialManager::TryGetMaterial(const std::string& name)
	{
		MaterialResource* pMaterial = FindAccessibleMaterial(name);
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::TryGetMaterial(...) failed. Material '{}' not found or inaccessible.", name);
			pMaterial = FindMaterial("errorMaterial");
		}
		return pMaterial != nullptr ? Material(*pMaterial) : Material();
	}
	GizmoMaterial MaterialManager::TryGetGizmoMaterial(const std::string& name)
	{
		GizmoMaterialResource* pMaterial = dynamic_cast<GizmoMaterialResource*>(FindAccessibleMaterial(name));
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::TryGetGizmoMaterial(...) failed. Material '{}' not found, inaccessible, or not a gizmo material.", name);
			return GizmoMaterial();
		}
		return *pMaterial;
	}
	ShadowMaterial MaterialManager::TryGetShadowMaterial(const std::string& name)
	{
		ShadowMaterialResource* pMaterial = dynamic_cast<ShadowMaterialResource*>(FindAccessibleMaterial(name));
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::TryGetShadowMaterial(...) failed. Material '{}' not found, inaccessible, or not a shadow material.", name);
			return ShadowMaterial();
		}
		return *pMaterial;
	}
	ShadowMaterial MaterialManager::GetDefaultShadowMaterial()
	{
		return s_defaultShadowMaterial;
	}
	DeferredMaterial MaterialManager::TryGetDeferredMaterial(const std::string& name)
	{
		DeferredMaterialResource* pMaterial = dynamic_cast<DeferredMaterialResource*>(FindAccessibleMaterial(name));
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::TryGetDeferredMaterial(...) failed. Material '{}' not found, inaccessible, or not a deferred material.", name);
			return DeferredMaterial();
		}
		return *pMaterial;
	}
	ForwardMaterial MaterialManager::TryGetForwardMaterial(const std::string& name)
	{
		ForwardMaterialResource* pMaterial = dynamic_cast<ForwardMaterialResource*>(FindAccessibleMaterial(name));
		if (pMaterial == nullptr)
		{
			LOG_WARN("MaterialManager::TryGetForwardMaterial(...) failed. Material '{}' not found, inaccessible, or not a forward material.", name);
			return ForwardMaterial();
		}
		return *pMaterial;
	}



	// Debugging:
	void MaterialManager::Print()
	{
		if (!s_isInitialized)
		{
			LOG_WARN("MaterialManager::Print() failed. Material manager is not initialized.");
			return;
		}

		LOG_TRACE("MaterialManager contents:");
		for (emberCommon::MaterialId materialId : s_materialSlotMap.GetActiveIds())
		{
			const ManagedMaterial* pManagedMaterial = s_materialSlotMap.TryGetValue(materialId);
			const emberCommon::ResourceAccessRights& accessRights = pManagedMaterial->accessRights;
			std::string materialName = *s_materialSlotMap.TryGetName(materialId);
			LOG_TRACE("  {}: index {}, generation {}, accessible {}, deletable {}, mutable {}", materialName, materialId.index, materialId.generation, accessRights.isAccessible, accessRights.isDeletable, accessRights.isMutable);
		}
	}



	// Private Methods:
	// Initialization/Cleanup:
	void MaterialManager::Init()
	{
		if (s_isInitialized)
			return;
		if (!GpuResourceFactory::s_isInitialized)
			throw std::runtime_error("MaterialManager::Init() failed. Gpu resource factory is not initialized.");

		LoadMaterialAssets(std::filesystem::path(ENGINE_SHADERS_DIR) / "materialAssets");
		DefaultGpuResources::InitializeBuiltInMaterials(
			TakeBackendMaterial("outlineMaterial"),
			TakeBackendMaterial("pbrDeferredLightingMaterial"),
			TakeBackendMaterial("presentMaterial"));

		MaterialResource* pErrorMaterial = FindMaterial("errorMaterial");
		if (pErrorMaterial == nullptr)
			throw std::runtime_error("MaterialManager::Init() failed. errorMaterial is missing.");
		s_pIErrorMaterial = pErrorMaterial->GetInterfaceHandle();
		GizmoMaterialResource* pErrorGizmoMaterial = dynamic_cast<GizmoMaterialResource*>(FindMaterial("errorGizmoMaterial"));
		if (pErrorGizmoMaterial == nullptr)
			throw std::runtime_error("MaterialManager::Init() failed. errorGizmoMaterial is missing or is not a gizmo material.");
		s_pIErrorGizmoMaterial = pErrorGizmoMaterial->GetInterfaceHandle();
		ShadowMaterialResource* pDefaultShadowMaterial = dynamic_cast<ShadowMaterialResource*>(FindMaterial("defaultShadowMaterial"));
		if (pDefaultShadowMaterial == nullptr)
			throw std::runtime_error("MaterialManager::Init() failed. defaultShadowMaterial is missing or is not a shadow material.");
		s_defaultShadowMaterial = *pDefaultShadowMaterial;

		s_isInitialized = true;
	}
	void MaterialManager::Clear()
	{
		if (!s_isInitialized)
			return;

		s_pIErrorMaterial = nullptr;
		s_pIErrorGizmoMaterial = nullptr;
		s_defaultShadowMaterial = ShadowMaterial();

		for (emberCommon::MaterialId materialId : s_materialSlotMap.GetActiveIds())
			s_materialSlotMap.Remove(materialId);
		s_isInitialized = false;
	}



	// Creation:
	void MaterialManager::CreateMaterial(const emberAssetLoader::MaterialAsset& materialAsset)
	{
		const std::string& name = materialAsset.materialName;
		if (FindMaterial(name) != nullptr)
		{
			LOG_WARN("MaterialManager::CreateMaterial(...) failed. Material '{}' already exists.", name);
			return;
		}

		MaterialShader materialShader = MaterialShaderManager::CreateMaterialShader(materialAsset);
		emberCommon::MaterialCreateInfo materialCreateInfo
		{
			materialAsset.GetMaterialPass(),
			std::monostate{},
			name
		};
		if (materialCreateInfo.materialPass == emberCommon::MaterialPass::gizmo)
			materialCreateInfo.renderMode = std::get<emberAssetLoader::MaterialAsset::GizmoSettings>(materialAsset.renderModeSettings).renderMode;
		else if (materialCreateInfo.materialPass == emberCommon::MaterialPass::forward)
			materialCreateInfo.renderMode = std::get<emberAssetLoader::MaterialAsset::ForwardSettings>(materialAsset.renderModeSettings).renderMode;

		std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial(GpuResourceFactory::CreateMaterial(materialShader.TryGetInterfaceHandle(), materialCreateInfo));
		if (pIMaterial == nullptr)
			throw std::runtime_error("MaterialManager::CreateMaterial(...) failed. Gpu resource factory returned nullptr for: " + name);
		if (pIMaterial->GetMaterialPass() != materialCreateInfo.materialPass)
			throw std::runtime_error("MaterialManager::CreateMaterial(...) failed. Gpu resource factory returned a material with the wrong material pass: " + name);

		// The constructors are private, so std::make_unique cannot be used:
		bool isMutable = materialAsset.accessRights.isMutable;
		std::unique_ptr<MaterialResource> pMaterial;
		switch (materialCreateInfo.materialPass)
		{
			case emberCommon::MaterialPass::gizmo:
				pMaterial.reset(new GizmoMaterialResource(name, std::move(pIMaterial), isMutable));
				break;
			case emberCommon::MaterialPass::shadow:
				pMaterial.reset(new ShadowMaterialResource(name, std::move(pIMaterial), isMutable));
				break;
			case emberCommon::MaterialPass::deferredGeometry:
				pMaterial.reset(new DeferredMaterialResource(name, std::move(pIMaterial), isMutable));
				break;
			case emberCommon::MaterialPass::forward:
				pMaterial.reset(new ForwardMaterialResource(name, std::move(pIMaterial), isMutable));
				break;
			default:
				pMaterial.reset(new MaterialResource(name, std::move(pIMaterial), isMutable));
				break;
		}
		StoreMaterial(std::move(pMaterial), materialAsset.accessRights);
	}



	// Management:
	MaterialResource* MaterialManager::StoreMaterial(std::unique_ptr<MaterialResource> pMaterial, const emberCommon::ResourceAccessRights& accessRights)
	{
		if (!pMaterial->IsValid())
		{
			LOG_WARN("MaterialManager::AddMaterial(...) failed. Material '{}' is uninitialized.", pMaterial->GetName());
			return nullptr;
		}
		std::string name = pMaterial->GetName();
		if (name.empty())
		{
			LOG_WARN("MaterialManager::AddMaterial(...) failed. Managed materials require a name.");
			return nullptr;
		}
		if (FindMaterial(name) != nullptr)
		{
			LOG_WARN("MaterialManager::AddMaterial(...) failed. Material '{}' already exists.", name);
			return nullptr;
		}
		MaterialResource* pStoredMaterial = pMaterial.get();
		s_materialSlotMap.Add(name, ManagedMaterial{ accessRights, std::move(pMaterial) });
		return pStoredMaterial;
	}
	MaterialResource* MaterialManager::FindMaterial(const std::string& name)
	{
		const ManagedMaterial* pManagedMaterial = s_materialSlotMap.TryGetValue(s_materialSlotMap.Find(name));
		return pManagedMaterial != nullptr ? pManagedMaterial->pMaterial.get() : nullptr;
	}
	MaterialResource* MaterialManager::FindAccessibleMaterial(const std::string& name)
	{
		const ManagedMaterial* pManagedMaterial = s_materialSlotMap.TryGetValue(s_materialSlotMap.Find(name));
		return pManagedMaterial != nullptr && pManagedMaterial->accessRights.isAccessible ? pManagedMaterial->pMaterial.get() : nullptr;
	}
	std::unique_ptr<emberBackendInterface::IMaterial> MaterialManager::TakeBackendMaterial(const std::string& name)
	{
		std::optional<ManagedMaterial> managedMaterial = s_materialSlotMap.Remove(s_materialSlotMap.Find(name));
		if (!managedMaterial)
			throw std::runtime_error("MaterialManager::TakeBackendMaterial(...) failed. Material not found: " + name);
		return std::move(managedMaterial->pMaterial->m_pIMaterial);
	}
}