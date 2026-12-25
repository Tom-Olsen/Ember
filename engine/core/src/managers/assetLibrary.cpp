#include "assetLibrary.h"
#include "logger.h"
#include "meshAssetLoader.h"
#include "meshGenerator.h"
#include <algorithm>
#include <stdexcept>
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
		{
			emberAssetLoader::MeshAsset meshAsset = emberAssetLoader::MeshAssetLoader::Load(assetPath);
			emberCommon::MeshGeometry geometry = emberAssetLoader::MeshAssetLoader::LoadGeometry(meshAsset);
			MeshResource mesh(meshAsset.meshName);
			mesh.MoveGeometry(std::move(geometry));
			AddMesh(meshAsset.assetId, std::move(mesh));
		}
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
			return {};
		return GetMesh(it->second);
	}
	Mesh AssetLibrary::GetMesh(const emberCommon::AssetId& id)
	{
		auto it = m_meshes.find(id);
		if (it == m_meshes.end())
			return {};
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



	// Cleanup:
	void AssetLibrary::Clear()
	{
		m_meshNames.clear();
		m_meshes.clear();
	}



	// Debugging:
	void AssetLibrary::Print() const
	{
		LOG_TRACE("Meshes:");
		for (const auto& [id, mesh] : m_meshes)
			LOG_TRACE("{} '{}'", id.ToString(), mesh.GetName());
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
		mesh.m_name = name;
	}
}