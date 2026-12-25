#pragma once
#include "commonAssetId.h"
#include <filesystem>
#include <string>



namespace emberAssetLoader
{
	struct MeshAsset
	{
	public: // Members:
		emberCommon::AssetId assetId;
		std::string meshName;	// file name without the .meshAsset.json extension
		std::filesystem::path sourcePath;
	};
}