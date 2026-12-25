#include "assetLibrary.h"
#include "logger.h"
#include "meshAssetLoader.h"
#include "meshGenerator.h"
#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>



namespace emberCore
{
	// Public Methods:
	// Asset loading:
	void AssetLibrary::LoadDefaultMeshes()
	{
		MeshResource quad = MeshGenerator::Quad();
		quad.SetName("quad");
		AddMesh(std::move(quad));

		MeshResource cube = MeshGenerator::Cube();
		cube.SetName("cube");
		AddMesh(std::move(cube));

		MeshResource fullScreenRenderQuad = MeshGenerator::FullScreenRenderQuad();
		fullScreenRenderQuad.SetName("fullScreenRenderQuad");
		AddMesh(std::move(fullScreenRenderQuad));

		MeshResource unitCubeInverse = MeshGenerator::Cube();
		unitCubeInverse.InvertFaces();
		unitCubeInverse.SetName("unitCubeInverse");
		AddMesh(std::move(unitCubeInverse));

		MeshResource halfCube = MeshGenerator::HalfCube();
		halfCube.SetName("halfCube");
		AddMesh(std::move(halfCube));

		AddMesh(MeshGenerator::CubeSphere(0.5f, 8, "cubeSphere"));
		AddMesh(MeshGenerator::HalfCubeSphere(0.5f, 8, "halfCubeSphere"));
		AddMesh(MeshGenerator::Capsule(0.5f, 3, 8, "capsule"));
		AddMesh(MeshGenerator::Disk(0.5f, 16, "disk"));
		AddMesh(MeshGenerator::ArcFlatUv(0.3f, 0.7f, Degrees(135.0f), 16, "arcFlatUv"));
		AddMesh(MeshGenerator::ArcCurvedUv(0.3f, 0.7f, Degrees(135.0f), 16, "arcCurvedUv"));
		AddMesh(MeshGenerator::ConeSmooth(0.5f, 1.0f, 16, "coneSmooth"));
		AddMesh(MeshGenerator::ConeFlat(0.5f, 1.0f, 16, "coneFlat"));
		AddMesh(MeshGenerator::ZylinderSmooth(0.5f, 1.0f, 16, "zylinderSmooth"));
		AddMesh(MeshGenerator::ZylinderFlat(0.5f, 1.0f, 16, "zylinderFlat"));
		AddMesh(MeshGenerator::ArrowSmooth(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 16, "arrowSmooth"));
		AddMesh(MeshGenerator::ArrowFlat(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 16, "arrowFlat"));

		MeshResource threeLeg = MeshGenerator::ThreeLeg();
		threeLeg.SetName("threeLeg");
		AddMesh(std::move(threeLeg));

		MeshResource fourLeg = MeshGenerator::FourLeg();
		fourLeg.SetName("fourLeg");
		AddMesh(std::move(fourLeg));

		MeshResource camera = MeshGenerator::Camera();
		camera.SetName("camera");
		AddMesh(std::move(camera));

		MeshResource frame = MeshGenerator::Frame(0.15f, 2.0f);
		frame.SetName("frame");
		AddMesh(std::move(frame));

		MeshResource translateHandleFrame = MeshGenerator::TranslateHandleFrame(0.5f, 5.0f);
		translateHandleFrame.SetName("translateHandleFrame");
		AddMesh(std::move(translateHandleFrame));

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
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(".meshAsset.json"))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Load and validate mesh assets:
		std::vector<emberAssetLoader::MeshAsset> meshAssets;
		meshAssets.reserve(assetPaths.size());
		std::unordered_set<std::string> meshNames;
		for (const std::filesystem::path& assetPath : assetPaths)
		{
			emberAssetLoader::MeshAsset meshAsset = emberAssetLoader::MeshAssetLoader::Load(assetPath);
			if (m_meshes.contains(meshAsset.meshName) || !meshNames.insert(meshAsset.meshName).second)
				throw std::runtime_error("AssetLibrary::LoadMeshAssets(...) failed. Mesh name already exists: " + meshAsset.meshName);
			meshAssets.push_back(std::move(meshAsset));
		}

		// Create meshes:
		for (const emberAssetLoader::MeshAsset& meshAsset : meshAssets)
		{
			emberCommon::MeshGeometry geometry = emberAssetLoader::MeshAssetLoader::LoadGeometry(meshAsset);
			MeshResource mesh(meshAsset.meshName);
			mesh.MoveGeometry(std::move(geometry));
			AddMesh(std::move(mesh));
		}
	}



	// Meshes:
	void AssetLibrary::AddMesh(MeshResource&& mesh)
	{
		std::string name = mesh.GetName();
		if (!m_meshes.try_emplace(name, std::move(mesh)).second)
			LOG_WARN("Mesh '{}' already exists in the asset library.", name);
	}
	Mesh AssetLibrary::GetMesh(const std::string& name)
	{
		auto it = m_meshes.find(name);
		if (it == m_meshes.end())
			return {};
		return it->second.GetHandle();
	}
	void AssetLibrary::DeleteMesh(const std::string& name)
	{
		m_meshes.erase(name);
	}



	// Debugging:
	void AssetLibrary::Print() const
	{
		LOG_TRACE("Meshes:");
		for (const auto& [name, mesh] : m_meshes)
			LOG_TRACE(name);
	}
}