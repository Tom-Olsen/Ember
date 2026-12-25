#pragma once
#include "commonMeshGeometry.h"
#include "jsonFwd.h"
#include "meshAsset.h"
#include <filesystem>
#include <string>
#include <string_view>



namespace emberAssetLoader
{
	class MeshAssetLoader
	{
	public: // Members:
		static constexpr std::string_view s_fileExtension = ".meshAsset.json";

	public: // Methods:
		static MeshAsset Load(const std::filesystem::path& path);
		static emberCommon::MeshGeometry LoadGeometry(const MeshAsset& meshAsset);



	private: // Methods:
		static std::string GetMeshName(const std::filesystem::path& path);
		static emberCommon::MeshGeometry LoadCsv(const std::filesystem::path& path);
		static void ValidateRootMembers(const nlohmann::json& json, const std::filesystem::path& path);
	};
}