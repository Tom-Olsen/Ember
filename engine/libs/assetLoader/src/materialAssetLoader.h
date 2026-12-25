#pragma once
#include "jsonFwd.h"
#include "materialAsset.h"
#include <filesystem>
#include <string>
#include <string_view>



namespace emberAssetLoader
{
	class MaterialAssetLoader
	{
	public: // Members:
		static constexpr std::string_view s_fileExtension = ".materialAsset.json";

	public: // Methods:
		static MaterialAsset Load(const std::filesystem::path& path);

	private: // Methods:
		static void ValidateRootMembers(const nlohmann::json& json, const std::filesystem::path& path);
		static emberCommon::MaterialPass ParseMaterialPass(const std::filesystem::path& path, const std::string& value);
		static void SetRenderModeSettings(MaterialAsset& materialAsset, const nlohmann::json& json, const std::filesystem::path& path, emberCommon::MaterialPass materialPass);
		static emberCommon::GizmoRenderMode ParseGizmoRenderMode(const std::filesystem::path& path, const std::string& value);
		static emberCommon::ForwardRenderMode ParseForwardRenderMode(const std::filesystem::path& path, const std::string& value);
		static void SetShaderStages(MaterialAsset& materialAsset, const nlohmann::json& json, const std::filesystem::path& path);
		static emberCommon::ShaderStage ParseShaderStage(const std::filesystem::path& path, const std::string& value);
		static void ValidateShaderStages(const MaterialAsset& materialAsset, const std::filesystem::path& path);
	};
}