#include "assetLibrary.h"
#include "commonComputeShaderCreateInfo.h"
#include "commonMaterialCreateInfo.h"
#include "computeShaderAssetLoader.h"
#include "deferredMaterial.h"
#include "forwardMaterial.h"
#include "gizmoMaterial.h"
#include "gpuResourceFactory.h"
#include "imageLoader.h"
#include "iComputeShader.h"
#include "iMaterial.h"
#include "iTexture.h"
#include "logger.h"
#include "materialAssetLoader.h"
#include "materialShader.h"
#include "materialShaderManager.h"
#include "meshAssetLoader.h"
#include "meshGenerator.h"
#include "shadowMaterial.h"
#include "texture2d.h"
#include "texture3d.h"
#include "textureAssetLoader.h"
#include "textureCube.h"
#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	AssetLibrary::AssetLibrary() = default;
	AssetLibrary::~AssetLibrary() = default;



	// Asset loading:
	void AssetLibrary::LoadDefaultMeshes()
	{
		// Built-in meshes have fixed ids so that serialized references survive restarts. Never change them.
		MeshResource quad = MeshGenerator::Quad();
		quad.SetName("quad");
		AddMesh(emberCommon::AssetId::FromString("785f090e-27fa-44cf-ad77-d7e3b214d586"), std::move(quad));

		MeshResource cube = MeshGenerator::Cube();
		cube.SetName("cube");
		AddMesh(emberCommon::AssetId::FromString("144a104f-4fc6-45d6-96f5-1b3429775b20"), std::move(cube));

		MeshResource fullScreenRenderQuad = MeshGenerator::FullScreenRenderQuad();
		fullScreenRenderQuad.SetName("fullScreenRenderQuad");
		AddMesh(emberCommon::AssetId::FromString("504e88ca-bec5-466e-ae32-d825218f2648"), std::move(fullScreenRenderQuad));

		MeshResource unitCubeInverse = MeshGenerator::Cube();
		unitCubeInverse.InvertFaces();
		unitCubeInverse.SetName("unitCubeInverse");
		AddMesh(emberCommon::AssetId::FromString("2823e31b-ee83-4435-b8ba-b27d85a1de91"), std::move(unitCubeInverse));

		MeshResource halfCube = MeshGenerator::HalfCube();
		halfCube.SetName("halfCube");
		AddMesh(emberCommon::AssetId::FromString("06a5d922-7786-45cb-93ce-f37940d4729d"), std::move(halfCube));

		AddMesh(emberCommon::AssetId::FromString("a7420f9a-cf54-451f-9b97-7942de8b18e3"), MeshGenerator::CubeSphere(0.5f, 8, "cubeSphere"));
		AddMesh(emberCommon::AssetId::FromString("c6616636-591e-427a-b0df-99276f178ecb"), MeshGenerator::HalfCubeSphere(0.5f, 8, "halfCubeSphere"));
		AddMesh(emberCommon::AssetId::FromString("898bbda4-e716-4880-be76-2a0c87517b7c"), MeshGenerator::Capsule(0.5f, 3, 8, "capsule"));
		AddMesh(emberCommon::AssetId::FromString("62b328c8-1814-435c-8dba-8518d7598e80"), MeshGenerator::Disk(0.5f, 16, "disk"));
		AddMesh(emberCommon::AssetId::FromString("27f0a0a5-97ec-43e0-b0e8-6e5770bc4792"), MeshGenerator::ArcFlatUv(0.3f, 0.7f, Degrees(135.0f), 16, "arcFlatUv"));
		AddMesh(emberCommon::AssetId::FromString("3c0e26d8-2506-4b1e-85f9-0a91635f43b2"), MeshGenerator::ArcCurvedUv(0.3f, 0.7f, Degrees(135.0f), 16, "arcCurvedUv"));
		AddMesh(emberCommon::AssetId::FromString("70dac311-7bd2-45d7-8e77-ea528a6b529f"), MeshGenerator::ConeSmooth(0.5f, 1.0f, 16, "coneSmooth"));
		AddMesh(emberCommon::AssetId::FromString("eb2a82e9-f693-4122-846b-c84c2fb27c3e"), MeshGenerator::ConeFlat(0.5f, 1.0f, 16, "coneFlat"));
		AddMesh(emberCommon::AssetId::FromString("d75f85d1-2949-42d2-b769-16ccaf2039e3"), MeshGenerator::ZylinderSmooth(0.5f, 1.0f, 16, "zylinderSmooth"));
		AddMesh(emberCommon::AssetId::FromString("0bf3fb1d-8c4c-424f-a8b9-4cc77725fc9e"), MeshGenerator::ZylinderFlat(0.5f, 1.0f, 16, "zylinderFlat"));
		AddMesh(emberCommon::AssetId::FromString("13f2d48e-6575-4caa-b191-8a5249c04e64"), MeshGenerator::ArrowSmooth(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 16, "arrowSmooth"));
		AddMesh(emberCommon::AssetId::FromString("24777490-3eec-464e-bd2a-01cb19ce000f"), MeshGenerator::ArrowFlat(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 16, "arrowFlat"));

		MeshResource threeLeg = MeshGenerator::ThreeLeg();
		threeLeg.SetName("threeLeg");
		AddMesh(emberCommon::AssetId::FromString("e82ecca9-5137-44a9-9183-8567b8d9f050"), std::move(threeLeg));

		MeshResource fourLeg = MeshGenerator::FourLeg();
		fourLeg.SetName("fourLeg");
		AddMesh(emberCommon::AssetId::FromString("7b93a416-7a20-4ab2-be4e-95ac72b16f17"), std::move(fourLeg));

		MeshResource camera = MeshGenerator::Camera();
		camera.SetName("camera");
		AddMesh(emberCommon::AssetId::FromString("3e0a6383-1daa-4729-b996-134174bf3c6b"), std::move(camera));

		MeshResource frame = MeshGenerator::Frame(0.15f, 2.0f);
		frame.SetName("frame");
		AddMesh(emberCommon::AssetId::FromString("f262253c-97bd-478e-93a8-35694b125f85"), std::move(frame));

		MeshResource translateHandleFrame = MeshGenerator::TranslateHandleFrame(0.5f, 5.0f);
		translateHandleFrame.SetName("translateHandleFrame");
		AddMesh(emberCommon::AssetId::FromString("88c06a91-0233-4223-a8fe-072ec9f19400"), std::move(translateHandleFrame));

		LoadMeshAssets(std::filesystem::path(ENGINE_RESOURCES_DIR) / "meshAssets");
	}
	void AssetLibrary::LoadDefaultTextures()
	{
		LoadTextureAssets(std::filesystem::path(ENGINE_RESOURCES_DIR) / "textureAssets");
	}
	void AssetLibrary::LoadDefaultMaterials()
	{
		LoadMaterialAssets(std::filesystem::path(ENGINE_SHADERS_DIR) / "materialAssets");

		m_errorMaterial = GetMaterial("error");
		m_errorGizmoMaterial = GetMaterial<GizmoMaterial>("errorGizmo");
		m_defaultShadowMaterial = GetMaterial<ShadowMaterial>("defaultShadow");
		if (!m_errorMaterial.IsValid() || !m_errorGizmoMaterial.IsValid() || !m_defaultShadowMaterial.IsValid())
			throw std::runtime_error("AssetLibrary::LoadDefaultMaterials() failed. Fallback materials 'error', 'errorGizmo' or 'defaultShadow' are missing or have the wrong material pass.");
	}
	void AssetLibrary::LoadDefaultComputeShaders()
	{
		LoadComputeShaderAssets(std::filesystem::path(ENGINE_SHADERS_DIR) / "computeShaderAssets");
	}
	void AssetLibrary::LoadMeshAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("AssetLibrary::LoadMeshAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(emberAssetLoader::MeshAssetLoader::s_fileExtension))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Create meshes: (AddMesh rejects ids and names that already exist)
		for (const std::filesystem::path& assetPath : assetPaths)
			AddMeshAsset(emberAssetLoader::MeshAssetLoader::Load(assetPath));
	}
	void AssetLibrary::LoadTextureAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("AssetLibrary::LoadTextureAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(emberAssetLoader::TextureAssetLoader::s_fileExtension))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Create textures: (AddTexture rejects ids and names that already exist)
		for (const std::filesystem::path& assetPath : assetPaths)
			AddTextureAsset(emberAssetLoader::TextureAssetLoader::Load(assetPath));
	}
	void AssetLibrary::LoadMaterialAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("AssetLibrary::LoadMaterialAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(emberAssetLoader::MaterialAssetLoader::s_fileExtension))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Create materials: (AddMaterial rejects ids and names that already exist)
		for (const std::filesystem::path& assetPath : assetPaths)
			AddMaterialAsset(emberAssetLoader::MaterialAssetLoader::Load(assetPath));
	}
	void AssetLibrary::LoadComputeShaderAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("AssetLibrary::LoadComputeShaderAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(emberAssetLoader::ComputeShaderAssetLoader::s_fileExtension))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Create compute shaders: (AddComputeShader rejects ids and names that already exist)
		for (const std::filesystem::path& assetPath : assetPaths)
			AddComputeShaderAsset(emberAssetLoader::ComputeShaderAssetLoader::Load(assetPath));
	}



	// Meshes:
	Mesh AssetLibrary::AddMesh(MeshResource&& mesh)
	{
		return AddMesh(emberCommon::AssetId::Generate(), std::move(mesh));
	}
	Mesh AssetLibrary::GetMesh(const std::string& name)
	{
		auto it = m_meshNames.find(name);
		if (it == m_meshNames.end())
		{
			LOG_WARN("AssetLibrary::GetMesh(...) failed. Mesh '{}' not found.", name);
			return {};
		}
		return GetMesh(it->second);
	}
	Mesh AssetLibrary::GetMesh(const emberCommon::AssetId& id)
	{
		auto it = m_meshes.find(id);
		if (it == m_meshes.end())
		{
			LOG_WARN("AssetLibrary::GetMesh(...) failed. Mesh with asset id '{}' not found.", id.ToString());
			return {};
		}
		return it->second.GetHandle();
	}
	void AssetLibrary::DeleteMesh(Mesh mesh)
	{
		if (!mesh.IsValid())
			return;
		if (mesh->m_pAssetLibrary != this)
			throw std::runtime_error("AssetLibrary::DeleteMesh(...) failed. Mesh is not owned by this library: " + mesh->m_name);
		m_meshNames.erase(mesh->m_name);
		m_meshes.erase(m_meshes.find(mesh->m_assetId));	// find first, erasing by key would reference the destroyed id
	}



	// Textures:
	Texture2d AssetLibrary::AddTexture(Texture2dResource&& texture)
	{
		return AddTexture(emberCommon::AssetId::Generate(), std::move(texture));
	}
	Texture3d AssetLibrary::AddTexture(Texture3dResource&& texture)
	{
		return AddTexture(emberCommon::AssetId::Generate(), std::move(texture));
	}
	TextureCube AssetLibrary::AddTexture(TextureCubeResource&& texture)
	{
		return AddTexture(emberCommon::AssetId::Generate(), std::move(texture));
	}
	Texture AssetLibrary::GetTexture(const std::string& name)
	{
		auto it = m_textureNames.find(name);
		if (it == m_textureNames.end())
		{
			LOG_WARN("AssetLibrary::GetTexture(...) failed. Texture '{}' not found.", name);
			return {};
		}
		return GetTexture(it->second);
	}
	template<typename T>
	T AssetLibrary::GetTexture(const std::string& name)
	{
		static_assert(std::is_same_v<T, Texture2d> || std::is_same_v<T, Texture3d> || std::is_same_v<T, TextureCube>, "Unsupported texture type.");
		using Resource = std::remove_pointer_t<decltype(std::declval<T>().Get())>;

		Texture texture = GetTexture(name);
		if (!texture.IsValid())
			return {};
		Resource* pTexture = dynamic_cast<Resource*>(texture.Get());
		if (pTexture == nullptr)
		{
			LOG_WARN("AssetLibrary::GetTexture<T>(...) failed. Texture '{}' does not have the requested type.", name);
			return {};
		}
		return *pTexture;
	}
	Texture AssetLibrary::GetTexture(const emberCommon::AssetId& id)
	{
		auto it = m_textures.find(id);
		if (it == m_textures.end())
		{
			LOG_WARN("AssetLibrary::GetTexture(...) failed. Texture with asset id '{}' not found.", id.ToString());
			return {};
		}
		return it->second->GetHandle();
	}
	void AssetLibrary::DeleteTexture(Texture texture)
	{
		if (!texture.IsValid())
			return;
		if (texture->m_pAssetLibrary != this)
			throw std::runtime_error("AssetLibrary::DeleteTexture(...) failed. Texture is not owned by this library: " + texture->m_name);
		m_textureNames.erase(texture->m_name);
		m_textures.erase(m_textures.find(texture->m_assetId));	// find first, erasing by key would reference the destroyed id
	}



	// Materials:
	GizmoMaterial AssetLibrary::AddMaterial(GizmoMaterialResource&& material)
	{
		return AddMaterial(emberCommon::AssetId::Generate(), std::move(material), { true, true, true });
	}
	ShadowMaterial AssetLibrary::AddMaterial(ShadowMaterialResource&& material)
	{
		return AddMaterial(emberCommon::AssetId::Generate(), std::move(material), { true, true, true });
	}
	DeferredMaterial AssetLibrary::AddMaterial(DeferredMaterialResource&& material)
	{
		return AddMaterial(emberCommon::AssetId::Generate(), std::move(material), { true, true, true });
	}
	ForwardMaterial AssetLibrary::AddMaterial(ForwardMaterialResource&& material)
	{
		return AddMaterial(emberCommon::AssetId::Generate(), std::move(material), { true, true, true });
	}
	Material AssetLibrary::GetMaterial(const std::string& name)
	{
		auto it = m_materialNames.find(name);
		if (it == m_materialNames.end())
		{
			LOG_WARN("AssetLibrary::GetMaterial(...) failed. Material '{}' not found.", name);
			return {};
		}
		return GetMaterial(it->second);
	}
	template<typename T>
	T AssetLibrary::GetMaterial(const std::string& name)
	{
		static_assert(std::is_same_v<T, GizmoMaterial> || std::is_same_v<T, ShadowMaterial> || std::is_same_v<T, DeferredMaterial> || std::is_same_v<T, ForwardMaterial>, "Unsupported material type.");
		using Resource = std::remove_pointer_t<decltype(std::declval<T>().Get())>;

		Material material = GetMaterial(name);
		if (!material.IsValid())
			return {};
		Resource* pMaterial = dynamic_cast<Resource*>(material.Get());
		if (pMaterial == nullptr)
		{
			LOG_WARN("AssetLibrary::GetMaterial<T>(...) failed. Material '{}' does not have the requested type.", name);
			return {};
		}
		return *pMaterial;
	}
	Material AssetLibrary::GetMaterial(const emberCommon::AssetId& id)
	{
		auto it = m_materials.find(id);
		if (it == m_materials.end())
		{
			LOG_WARN("AssetLibrary::GetMaterial(...) failed. Material with asset id '{}' not found.", id.ToString());
			return {};
		}
		if (!it->second.accessRights.isAccessible)
		{
			LOG_WARN("AssetLibrary::GetMaterial(...) failed. Material '{}' is not accessible.", it->second.pMaterial->m_name);
			return {};
		}
		return it->second.pMaterial->GetHandle();
	}
	Material AssetLibrary::GetErrorMaterial() const
	{
		return m_errorMaterial;
	}
	GizmoMaterial AssetLibrary::GetErrorGizmoMaterial() const
	{
		return m_errorGizmoMaterial;
	}
	ShadowMaterial AssetLibrary::GetDefaultShadowMaterial() const
	{
		return m_defaultShadowMaterial;
	}
	void AssetLibrary::DeleteMaterial(Material material)
	{
		if (!material.IsValid())
			return;
		if (material->m_pAssetLibrary != this)
			throw std::runtime_error("AssetLibrary::DeleteMaterial(...) failed. Material is not owned by this library: " + material->m_name);
		auto it = m_materials.find(material->m_assetId);
		if (!it->second.accessRights.isDeletable)
		{
			LOG_WARN("AssetLibrary::DeleteMaterial(...) material '{}' was not deleted. It is required until shutdown.", material->m_name);
			return;
		}
		m_materialNames.erase(material->m_name);
		m_materials.erase(it);
	}
	std::unique_ptr<emberBackendInterface::IMaterial> AssetLibrary::ExtractBackendMaterial(const std::string& name)
	{
		auto it = m_materialNames.find(name);
		if (it == m_materialNames.end())
			throw std::runtime_error("AssetLibrary::ExtractBackendMaterial(...) failed. Material not found: " + name);
		auto materialIt = m_materials.find(it->second);
		std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial = std::move(materialIt->second.pMaterial->m_pIMaterial);
		m_materials.erase(materialIt);
		m_materialNames.erase(it);
		return pIMaterial;
	}



	// Compute shaders:
	ComputeShader AssetLibrary::GetComputeShader(const std::string& name)
	{
		auto it = m_computeShaderNames.find(name);
		if (it == m_computeShaderNames.end())
		{
			LOG_WARN("AssetLibrary::GetComputeShader(...) failed. Compute shader '{}' not found.", name);
			return {};
		}
		return GetComputeShader(it->second);
	}
	ComputeShader AssetLibrary::GetComputeShader(const emberCommon::AssetId& id)
	{
		auto it = m_computeShaders.find(id);
		if (it == m_computeShaders.end())
		{
			LOG_WARN("AssetLibrary::GetComputeShader(...) failed. Compute shader with asset id '{}' not found.", id.ToString());
			return {};
		}
		if (!it->second.accessRights.isAccessible)
		{
			LOG_WARN("AssetLibrary::GetComputeShader(...) failed. Compute shader '{}' is not accessible.", it->second.computeShader.m_name);
			return {};
		}
		return it->second.computeShader.GetHandle();
	}
	void AssetLibrary::DeleteComputeShader(ComputeShader computeShader)
	{
		if (!computeShader.IsValid())
			return;
		if (computeShader->m_pAssetLibrary != this)
			throw std::runtime_error("AssetLibrary::DeleteComputeShader(...) failed. Compute shader is not owned by this library: " + computeShader->m_name);
		auto it = m_computeShaders.find(computeShader->m_assetId);
		if (!it->second.accessRights.isDeletable)
		{
			LOG_WARN("AssetLibrary::DeleteComputeShader(...) compute shader '{}' was not deleted. It is required until shutdown.", computeShader->m_name);
			return;
		}
		m_computeShaderNames.erase(computeShader->m_name);
		m_computeShaders.erase(it);
	}
	std::unique_ptr<emberBackendInterface::IComputeShader> AssetLibrary::ExtractBackendComputeShader(const std::string& name)
	{
		auto it = m_computeShaderNames.find(name);
		if (it == m_computeShaderNames.end())
			throw std::runtime_error("AssetLibrary::ExtractBackendComputeShader(...) failed. Compute shader not found: " + name);
		auto computeShaderIt = m_computeShaders.find(it->second);
		std::unique_ptr<emberBackendInterface::IComputeShader> pIComputeShader = std::move(computeShaderIt->second.computeShader.m_pIComputeShader);
		m_computeShaders.erase(computeShaderIt);
		m_computeShaderNames.erase(it);
		return pIComputeShader;
	}



	// Cleanup:
	void AssetLibrary::Clear()
	{
		m_meshNames.clear();
		m_meshes.clear();
		m_textureNames.clear();
		m_textures.clear();
		m_errorMaterial = Material();
		m_errorGizmoMaterial = GizmoMaterial();
		m_defaultShadowMaterial = ShadowMaterial();
		m_materialNames.clear();
		m_materials.clear();
		m_computeShaderNames.clear();
		m_computeShaders.clear();
	}



	// Debugging:
	void AssetLibrary::Print() const
	{
		LOG_TRACE("Meshes:");
		for (const auto& [id, mesh] : m_meshes)
			LOG_TRACE("{} '{}'", id.ToString(), mesh.GetName());
		LOG_TRACE("Textures:");
		for (const auto& [id, pTexture] : m_textures)
			LOG_TRACE("{} '{}'", id.ToString(), pTexture->GetName());
		LOG_TRACE("Materials:");
		for (const auto& [id, materialEntry] : m_materials)
			LOG_TRACE("{} '{}'", id.ToString(), materialEntry.pMaterial->GetName());
		LOG_TRACE("Compute shaders:");
		for (const auto& [id, computeShaderEntry] : m_computeShaders)
			LOG_TRACE("{} '{}'", id.ToString(), computeShaderEntry.computeShader.GetName());
	}



	// Private Methods:
	// Meshes:
	Mesh AssetLibrary::AddMesh(const emberCommon::AssetId& id, MeshResource&& mesh)
	{
		// Error handling:
		const std::string& name = mesh.GetName();
		if (!id.IsValid())
			throw std::runtime_error("AssetLibrary::AddMesh(...) failed. Invalid asset id for mesh '" + name + "'.");
		if (m_meshes.contains(id))
			throw std::runtime_error("AssetLibrary::AddMesh(...) failed. Asset id of mesh '" + name + "' already exists: " + id.ToString());
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::AddMesh(...) mesh was not added. Meshes in the asset library require a name.");
			return {};
		}
		if (m_meshNames.contains(name))
		{
			LOG_WARN("AssetLibrary::AddMesh(...) mesh '{}' was not added. A mesh with this name already exists.", name);
			return {};
		}

		m_meshNames.emplace(name, id);
		MeshResource& ownedMesh = m_meshes.try_emplace(id, std::move(mesh)).first->second;
		ownedMesh.m_pAssetLibrary = this;
		ownedMesh.m_assetId = id;
		return ownedMesh.GetHandle();
	}
	void AssetLibrary::AddMeshAsset(const emberAssetLoader::MeshAsset& meshAsset)
	{
		emberCommon::MeshGeometry geometry = emberAssetLoader::MeshAssetLoader::LoadGeometry(meshAsset);
		MeshResource mesh(meshAsset.meshName);
		mesh.MoveGeometry(std::move(geometry));
		AddMesh(meshAsset.assetId, std::move(mesh));
	}
	void AssetLibrary::RenameMesh(MeshResource& mesh, const std::string& name)
	{
		// Error handling:
		if (mesh.m_name == name)
			return;
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::RenameMesh(...) mesh '{}' was not renamed. Meshes in the asset library require a name.", mesh.m_name);
			return;
		}
		if (m_meshNames.contains(name))
		{
			LOG_WARN("AssetLibrary::RenameMesh(...) mesh '{}' was not renamed. A mesh with the name '{}' already exists.", mesh.m_name, name);
			return;
		}

		// Update lookup and resource name together:
		m_meshNames.emplace(name, mesh.m_assetId);
		m_meshNames.erase(mesh.m_name);
		mesh.ApplyName(name);
	}



	// Textures:
	template<typename Resource>
	ResourceHandle<Resource> AssetLibrary::AddTexture(const emberCommon::AssetId& id, Resource&& texture)
	{
		// Error handling:
		const std::string& name = texture.GetName();
		if (!id.IsValid())
			throw std::runtime_error("AssetLibrary::AddTexture(...) failed. Invalid asset id for texture '" + name + "'.");
		if (m_textures.contains(id))
			throw std::runtime_error("AssetLibrary::AddTexture(...) failed. Asset id of texture '" + name + "' already exists: " + id.ToString());
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::AddTexture(...) texture was not added. Textures in the asset library require a name.");
			return {};
		}
		if (m_textureNames.contains(name))
		{
			LOG_WARN("AssetLibrary::AddTexture(...) texture '{}' was not added. A texture with this name already exists.", name);
			return {};
		}

		m_textureNames.emplace(name, id);
		std::unique_ptr<Resource> pOwnedTexture = std::make_unique<Resource>(std::move(texture));
		pOwnedTexture->m_pAssetLibrary = this;
		pOwnedTexture->m_assetId = id;
		ResourceHandle<Resource> handle = *pOwnedTexture;
		m_textures.emplace(id, std::move(pOwnedTexture));
		return handle;
	}
	void AssetLibrary::AddTextureAsset(const emberAssetLoader::TextureAsset& textureAsset)
	{
		// Load image data:
		emberAssetLoader::ImageData imageData;
		switch (textureAsset.textureType)
		{
			case emberCommon::TextureType::texture2d:
				imageData = emberAssetLoader::ImageLoader::LoadFile(textureAsset.sourcePath, textureAsset.format.channels, textureAsset.flipImage);
				break;
			case emberCommon::TextureType::textureCube:
				imageData = emberAssetLoader::ImageLoader::LoadCubeFiles(textureAsset.sourcePath, textureAsset.format.channels, textureAsset.flipImage);
				break;
			default:
				throw std::runtime_error("AssetLibrary::AddTextureAsset(...) failed. Unsupported file-based texture type for: " + textureAsset.textureName);
		}

		// Validate read data:
		if (imageData.width <= 0 || imageData.height <= 0 || imageData.channels != textureAsset.format.channels || imageData.pixels.empty())
			throw std::runtime_error("AssetLibrary::AddTextureAsset(...) failed. Invalid image data for: " + textureAsset.textureName);
		if (textureAsset.textureType == emberCommon::TextureType::textureCube && imageData.width != imageData.height)
			throw std::runtime_error("AssetLibrary::AddTextureAsset(...) failed. Cubemap faces must be square for: " + textureAsset.textureName);

		// Create texture from imageData:
		if (textureAsset.textureType == emberCommon::TextureType::texture2d)
		{
			emberBackendInterface::ITexture* pITexture = GpuResourceFactory::CreateTexture2d(imageData.width, imageData.height, textureAsset.format, textureAsset.usage, emberCommon::TextureImageCountMode::single, imageData.pixels.data());
			AddTexture(textureAsset.assetId, Texture2dResource(textureAsset.textureName, pITexture, textureAsset.usage));
		}
		else
		{
			emberBackendInterface::ITexture* pITexture = GpuResourceFactory::CreateTextureCube(imageData.width, imageData.height, textureAsset.format, textureAsset.usage, emberCommon::TextureImageCountMode::single, imageData.pixels.data());
			AddTexture(textureAsset.assetId, TextureCubeResource(textureAsset.textureName, pITexture, textureAsset.usage));
		}
	}
	void AssetLibrary::RenameTexture(TextureResource& texture, const std::string& name)
	{
		// Error handling:
		if (texture.m_name == name)
			return;
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::RenameTexture(...) texture '{}' was not renamed. Textures in the asset library require a name.", texture.m_name);
			return;
		}
		if (m_textureNames.contains(name))
		{
			LOG_WARN("AssetLibrary::RenameTexture(...) texture '{}' was not renamed. A texture with the name '{}' already exists.", texture.m_name, name);
			return;
		}

		// Update lookup and resource name together:
		m_textureNames.emplace(name, texture.m_assetId);
		m_textureNames.erase(texture.m_name);
		texture.ApplyName(name);
	}



	// Materials:
	template<typename Resource>
	ResourceHandle<Resource> AssetLibrary::AddMaterial(const emberCommon::AssetId& id, Resource&& material, const emberCommon::ResourceAccessRights& accessRights)
	{
		// Error handling:
		const std::string& name = material.GetName();
		if (!id.IsValid())
			throw std::runtime_error("AssetLibrary::AddMaterial(...) failed. Invalid asset id for material '" + name + "'.");
		if (m_materials.contains(id))
			throw std::runtime_error("AssetLibrary::AddMaterial(...) failed. Asset id of material '" + name + "' already exists: " + id.ToString());
		if (material.IsEmpty())
		{
			LOG_WARN("AssetLibrary::AddMaterial(...) material '{}' was not added. It is uninitialized.", name);
			return {};
		}
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::AddMaterial(...) material was not added. Materials in the asset library require a name.");
			return {};
		}
		if (m_materialNames.contains(name))
		{
			LOG_WARN("AssetLibrary::AddMaterial(...) material '{}' was not added. A material with this name already exists.", name);
			return {};
		}

		m_materialNames.emplace(name, id);
		std::unique_ptr<Resource> pOwnedMaterial(new Resource(std::move(material)));	// std::make_unique cannot access the protected move constructor of MaterialResource
		pOwnedMaterial->m_pAssetLibrary = this;
		pOwnedMaterial->m_assetId = id;
		ResourceHandle<Resource> handle = *pOwnedMaterial;
		m_materials.emplace(id, MaterialEntry{ accessRights, std::move(pOwnedMaterial) });
		return handle;
	}
	void AssetLibrary::AddMaterialAsset(const emberAssetLoader::MaterialAsset& materialAsset)
	{
		// Create backend material:
		const std::string& name = materialAsset.materialName;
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
		MaterialShader materialShader = MaterialShaderManager::CreateMaterialShader(materialAsset);
		std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial(GpuResourceFactory::CreateMaterial(materialShader.TryGetInterfaceHandle(), materialCreateInfo));

		// Validate backend material:
		if (pIMaterial == nullptr)
			throw std::runtime_error("AssetLibrary::AddMaterialAsset(...) failed. Gpu resource factory returned nullptr for: " + name);
		if (pIMaterial->GetMaterialPass() != materialCreateInfo.materialPass)
			throw std::runtime_error("AssetLibrary::AddMaterialAsset(...) failed. Gpu resource factory returned a material with the wrong material pass: " + name);

		// Create material:
		const emberCommon::ResourceAccessRights& accessRights = materialAsset.accessRights;
		switch (materialCreateInfo.materialPass)
		{
			case emberCommon::MaterialPass::gizmo:
				AddMaterial(materialAsset.assetId, GizmoMaterialResource(name, std::move(pIMaterial), accessRights.isMutable), accessRights);
				break;
			case emberCommon::MaterialPass::shadow:
				AddMaterial(materialAsset.assetId, ShadowMaterialResource(name, std::move(pIMaterial), accessRights.isMutable), accessRights);
				break;
			case emberCommon::MaterialPass::deferredGeometry:
				AddMaterial(materialAsset.assetId, DeferredMaterialResource(name, std::move(pIMaterial), accessRights.isMutable), accessRights);
				break;
			case emberCommon::MaterialPass::forward:
				AddMaterial(materialAsset.assetId, ForwardMaterialResource(name, std::move(pIMaterial), accessRights.isMutable), accessRights);
				break;
			default:
				AddMaterial(materialAsset.assetId, MaterialResource(name, std::move(pIMaterial), accessRights.isMutable), accessRights);
				break;
		}
	}



	// Compute shaders:
	ComputeShader AssetLibrary::AddComputeShader(const emberCommon::AssetId& id, ComputeShaderResource&& computeShader, const emberCommon::ResourceAccessRights& accessRights)
	{
		// Error handling:
		const std::string& name = computeShader.GetName();
		if (!id.IsValid())
			throw std::runtime_error("AssetLibrary::AddComputeShader(...) failed. Invalid asset id for compute shader '" + name + "'.");
		if (m_computeShaders.contains(id))
			throw std::runtime_error("AssetLibrary::AddComputeShader(...) failed. Asset id of compute shader '" + name + "' already exists: " + id.ToString());
		if (name.empty())
		{
			LOG_WARN("AssetLibrary::AddComputeShader(...) compute shader was not added. Compute shaders in the asset library require a name.");
			return {};
		}
		if (m_computeShaderNames.contains(name))
		{
			LOG_WARN("AssetLibrary::AddComputeShader(...) compute shader '{}' was not added. A compute shader with this name already exists.", name);
			return {};
		}

		m_computeShaderNames.emplace(name, id);
		ComputeShaderResource& ownedComputeShader = m_computeShaders.emplace(id, ComputeShaderEntry{ accessRights, std::move(computeShader) }).first->second.computeShader;
		ownedComputeShader.m_pAssetLibrary = this;
		ownedComputeShader.m_assetId = id;
		return ownedComputeShader.GetHandle();
	}
	void AssetLibrary::AddComputeShaderAsset(const emberAssetLoader::ComputeShaderAsset& computeShaderAsset)
	{
		// Create backend compute shader:
		const std::string& name = computeShaderAsset.computeShaderName;
		emberCommon::ComputeShaderCreateInfo computeShaderCreateInfo
		{
			computeShaderAsset.binaryPath,
			computeShaderAsset.features,
			name
		};
		std::unique_ptr<emberBackendInterface::IComputeShader> pIComputeShader(GpuResourceFactory::CreateComputeShader(computeShaderCreateInfo));
		if (pIComputeShader == nullptr)
			throw std::runtime_error("AssetLibrary::AddComputeShaderAsset(...) failed. Gpu resource factory returned nullptr for: " + name);

		// Create compute shader:
		const emberCommon::ResourceAccessRights& accessRights = computeShaderAsset.accessRights;
		AddComputeShader(computeShaderAsset.assetId, ComputeShaderResource(name, std::move(pIComputeShader), accessRights.isMutable), accessRights);
	}
	ComputeShader AssetLibrary::CopyComputeShader(const AssetLibrary& sourceLibrary, const emberCommon::AssetId& id)
	{
		auto it = sourceLibrary.m_computeShaders.find(id);
		if (it == sourceLibrary.m_computeShaders.end())
			throw std::runtime_error("AssetLibrary::CopyComputeShader(...) failed. Compute shader not found in the source library: " + id.ToString());

		const ComputeShaderResource& source = it->second.computeShader;
		std::unique_ptr<emberBackendInterface::IComputeShader> pIComputeShader(GpuResourceFactory::CloneComputeShader(source.GetInterfaceHandle()));
		if (pIComputeShader == nullptr)
			throw std::runtime_error("AssetLibrary::CopyComputeShader(...) failed. Gpu resource factory returned nullptr for: " + source.m_name);

		const emberCommon::ResourceAccessRights& accessRights = it->second.accessRights;
		return AddComputeShader(id, ComputeShaderResource(source.m_name, std::move(pIComputeShader), accessRights.isMutable), accessRights);
	}



	// Explicit template instantiations:
	template GizmoMaterial AssetLibrary::GetMaterial<GizmoMaterial>(const std::string& name);
	template ShadowMaterial AssetLibrary::GetMaterial<ShadowMaterial>(const std::string& name);
	template DeferredMaterial AssetLibrary::GetMaterial<DeferredMaterial>(const std::string& name);
	template ForwardMaterial AssetLibrary::GetMaterial<ForwardMaterial>(const std::string& name);
	template Texture2d AssetLibrary::GetTexture<Texture2d>(const std::string& name);
	template Texture3d AssetLibrary::GetTexture<Texture3d>(const std::string& name);
	template TextureCube AssetLibrary::GetTexture<TextureCube>(const std::string& name);
}