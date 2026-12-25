#include "assetManager.h"
#include "assetLibrary.h"
#include "defaultGpuResources.h"
#include "deferredMaterial.h"
#include "forwardMaterial.h"
#include "gizmoMaterial.h"
#include "iComputeShader.h"
#include "iMaterial.h"
#include "shadowMaterial.h"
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
	void AssetManager::LoadMaterialAssets(const std::filesystem::path& directoryPath)
	{
		if (!s_isInitialized)
			throw std::runtime_error("AssetManager::LoadMaterialAssets(...) failed. Asset manager is not initialized.");
		s_activeLibrary.LoadMaterialAssets(directoryPath);
	}
	void AssetManager::LoadComputeShaderAssets(const std::filesystem::path& directoryPath)
	{
		if (!s_isInitialized)
			throw std::runtime_error("AssetManager::LoadComputeShaderAssets(...) failed. Asset manager is not initialized.");
		s_activeLibrary.LoadComputeShaderAssets(directoryPath);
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



	// Materials:
	GizmoMaterial AssetManager::AddMaterial(GizmoMaterialResource&& material)
	{
		return s_activeLibrary.AddMaterial(std::move(material));
	}
	ShadowMaterial AssetManager::AddMaterial(ShadowMaterialResource&& material)
	{
		return s_activeLibrary.AddMaterial(std::move(material));
	}
	DeferredMaterial AssetManager::AddMaterial(DeferredMaterialResource&& material)
	{
		return s_activeLibrary.AddMaterial(std::move(material));
	}
	ForwardMaterial AssetManager::AddMaterial(ForwardMaterialResource&& material)
	{
		return s_activeLibrary.AddMaterial(std::move(material));
	}
	Material AssetManager::GetMaterial(const std::string& name)
	{
		return s_activeLibrary.GetMaterial(name);
	}
	template<typename T>
	T AssetManager::GetMaterial(const std::string& name)
	{
		return s_activeLibrary.GetMaterial<T>(name);
	}
	Material AssetManager::GetMaterial(const emberCommon::AssetId& id)
	{
		return s_activeLibrary.GetMaterial(id);
	}
	Material AssetManager::GetErrorMaterial()
	{
		return s_activeLibrary.GetErrorMaterial();
	}
	GizmoMaterial AssetManager::GetErrorGizmoMaterial()
	{
		return s_activeLibrary.GetErrorGizmoMaterial();
	}
	ShadowMaterial AssetManager::GetDefaultShadowMaterial()
	{
		return s_activeLibrary.GetDefaultShadowMaterial();
	}
	void AssetManager::DeleteMaterial(Material material)
	{
		s_activeLibrary.DeleteMaterial(material);
	}



	// Compute shaders:
	ComputeShader AssetManager::GetComputeShader(const std::string& name)
	{
		return s_activeLibrary.GetComputeShader(name);
	}
	ComputeShader AssetManager::GetComputeShader(const emberCommon::AssetId& id)
	{
		return s_activeLibrary.GetComputeShader(id);
	}
	void AssetManager::DeleteComputeShader(ComputeShader computeShader)
	{
		s_activeLibrary.DeleteComputeShader(computeShader);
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
		s_activeLibrary.LoadDefaultMaterials();
		s_activeLibrary.LoadDefaultComputeShaders();

		// The backend owns the materials and compute shaders of its internal passes:
		DefaultGpuResources::InitializeBuiltInMaterials(
			s_activeLibrary.ExtractBackendMaterial("outline"),
			s_activeLibrary.ExtractBackendMaterial("pbrDeferredLighting"),
			s_activeLibrary.ExtractBackendMaterial("present"));
		DefaultGpuResources::InitializeBuiltInComputeShaders(
			s_activeLibrary.ExtractBackendComputeShader("gammaCorrection"),
			s_activeLibrary.ExtractBackendComputeShader("outlineComposite"),
			s_activeLibrary.ExtractBackendComputeShader("outlineHorizontalMaskExpansion"),
			s_activeLibrary.ExtractBackendComputeShader("outlineVerticalMaskExpansion"));
		s_isInitialized = true;
	}
	void AssetManager::Clear()
	{
		s_activeLibrary.Clear();
		s_isInitialized = false;
	}



	// Explicit template instantiations:
	template EMBER_CORE_API GizmoMaterial AssetManager::GetMaterial<GizmoMaterial>(const std::string& name);
	template EMBER_CORE_API ShadowMaterial AssetManager::GetMaterial<ShadowMaterial>(const std::string& name);
	template EMBER_CORE_API DeferredMaterial AssetManager::GetMaterial<DeferredMaterial>(const std::string& name);
	template EMBER_CORE_API ForwardMaterial AssetManager::GetMaterial<ForwardMaterial>(const std::string& name);
	template EMBER_CORE_API Texture2d AssetManager::GetTexture<Texture2d>(const std::string& name);
	template EMBER_CORE_API Texture3d AssetManager::GetTexture<Texture3d>(const std::string& name);
	template EMBER_CORE_API TextureCube AssetManager::GetTexture<TextureCube>(const std::string& name);
}