#pragma once
#include "commonAssetId.h"
#include "commonResourceAccessRights.h"
#include "jsonFwd.h"
#include <filesystem>
#include <string>
#include <string_view>



namespace emberAssetLoader
{
	namespace JsonUtility
	{
		nlohmann::json LoadObject(const std::filesystem::path& path);
		bool GetRequiredBool(const nlohmann::json& json, const std::filesystem::path& jsonPath, std::string_view memberName);
		std::string GetRequiredString(const nlohmann::json& json, const std::filesystem::path& jsonPath, std::string_view memberName);
		emberCommon::AssetId GetRequiredAssetId(const nlohmann::json& json, const std::filesystem::path& jsonPath, std::string_view memberName);
		emberCommon::ResourceAccessRights GetResourceAccessRights(const nlohmann::json& json, const std::filesystem::path& jsonPath);
		std::string GetAssetName(const std::filesystem::path& jsonPath, std::string_view fileExtension);	// file name without the given extension
		std::filesystem::path ResolveFilePath(const std::filesystem::path& jsonPath, const std::string& filePath, std::string_view memberName);
	};
}