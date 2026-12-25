#pragma once
#include "commonAssetId.h"
#include "commonComputeShaderFeatures.h"
#include "commonResourceAccessRights.h"
#include <filesystem>
#include <string>



namespace emberAssetLoader
{
	struct ComputeShaderAsset
	{
		// Members:
		emberCommon::AssetId assetId;
		std::string computeShaderName;	// file name without the .computeShaderAsset.json extension
		std::filesystem::path sourcePath;
		std::filesystem::path binaryPath;
		emberCommon::ComputeShaderFeatures features;
		emberCommon::ResourceAccessRights accessRights;
	};
}