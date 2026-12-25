#include "textureManager.h"
#include "gpuResourceFactory.h"
#include "imageLoader.h"
#include "iTexture.h"
#include "logger.h"
#include "texture2d.h"
#include "texture3d.h"
#include "textureAssetLoader.h"
#include "textureCube.h"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>



namespace emberCore
{
	// Static members:
	bool TextureManager::s_isInitialized = false;
	std::unordered_map<std::string, std::unique_ptr<TextureResource>> TextureManager::s_textures;



	// Public methods:
	// Asset loading:
	void TextureManager::LoadTextureAssets(const std::filesystem::path& directoryPath)
	{
		// Error handling:
		if (!s_isInitialized)
			throw std::runtime_error("TextureManager::LoadTextureAssets(...) failed. Texture manager is not initialized.");
		if (!std::filesystem::is_directory(directoryPath))
			throw std::runtime_error("TextureManager::LoadTextureAssets(...) failed. Directory does not exist: " + directoryPath.string());

		// Collect asset paths:
		std::vector<std::filesystem::path> assetPaths;
		for (const std::filesystem::directory_entry& directoryEntry : std::filesystem::directory_iterator(directoryPath))
		{
			if (directoryEntry.is_regular_file() && directoryEntry.path().filename().string().ends_with(".textureAsset.json"))
				assetPaths.push_back(directoryEntry.path());
		}
		std::sort(assetPaths.begin(), assetPaths.end());

		// Load and validate texture assets:
		std::vector<emberAssetLoader::TextureAsset> textureAssets;
		textureAssets.reserve(assetPaths.size());
		std::unordered_set<std::string> textureNames;
		for (const std::filesystem::path& assetPath : assetPaths)
		{
			emberAssetLoader::TextureAsset textureAsset = emberAssetLoader::TextureAssetLoader::Load(assetPath);
			if (s_textures.contains(textureAsset.textureName) || !textureNames.insert(textureAsset.textureName).second)
				throw std::runtime_error("TextureManager::LoadTextureAssets(...) failed. Texture name already exists: " + textureAsset.textureName);
			textureAssets.push_back(std::move(textureAsset));
		}

		// Create textures:
		for (const emberAssetLoader::TextureAsset& textureAsset : textureAssets)
			s_textures.emplace(textureAsset.textureName, CreateTexture(textureAsset));
	}



	// Getters:
	Texture TextureManager::GetTexture(const std::string& name)
	{
		auto it = s_textures.find(name);
		if (it == s_textures.end())
			throw std::runtime_error("TextureManager::GetTexture(...) failed. Texture not found: " + name);
		return *it->second;
	}
	template<typename T>
	T TextureManager::GetTexture(const std::string& name)
	{
		static_assert(std::is_same_v<T, Texture2d> || std::is_same_v<T, Texture3d> || std::is_same_v<T, TextureCube>, "Unsupported texture type.");
		using Resource = std::remove_pointer_t<decltype(std::declval<T>().Get())>;

		Resource* pTexture = dynamic_cast<Resource*>(GetTexture(name).Get());
		if (pTexture == nullptr)
			throw std::runtime_error("TextureManager::GetTexture<T>(...) failed. Texture type does not match the requested type: " + name);
		return *pTexture;
	}
	Texture TextureManager::TryGetTexture(const std::string& name)
	{
		auto it = s_textures.find(name);
		if (it != s_textures.end())
			return *it->second;
		LOG_WARN("TextureManager::TryGetTexture(...) failed. Texture '{}' not found.", name);
		return {};
	}



	// Deleter:
	void TextureManager::DeleteTexture(const std::string& name)
	{
		if (s_textures.erase(name) == 0)
			LOG_WARN("TextureManager::DeleteTexture(...) failed. Texture '{}' not found.", name);
	}



	// Debugging:
	void TextureManager::Print()
	{
		LOG_TRACE("Names of all managed textures:");
		for (const auto& [name, pTexture] : s_textures)
			LOG_TRACE("  {}", name);
	}



	// Private methods:
	// Initialization/Cleanup:
	void TextureManager::Init()
	{
		if (s_isInitialized)
			return;
		if (!GpuResourceFactory::s_isInitialized)
			throw std::runtime_error("TextureManager::Init() failed. Gpu resource factory is not initialized.");
		s_isInitialized = true;
		LoadTextureAssets(std::filesystem::path(ENGINE_RESOURCES_DIR) / "textureAssets");
	}
	void TextureManager::Clear()
	{
		s_textures.clear();
		s_isInitialized = false;
	}



	// Asset creation:
	std::unique_ptr<TextureResource> TextureManager::CreateTexture(const emberAssetLoader::TextureAsset& textureAsset)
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
				throw std::runtime_error("TextureManager::CreateTexture(...) failed. Unsupported file-based texture type for: " + textureAsset.textureName);
		}

		// Validate read data:
		if (imageData.width <= 0 || imageData.height <= 0 || imageData.channels != textureAsset.format.channels || imageData.pixels.empty())
			throw std::runtime_error("TextureManager::CreateTexture(...) failed. Invalid image data for: " + textureAsset.textureName);
		if (textureAsset.textureType == emberCommon::TextureType::textureCube && imageData.width != imageData.height)
			throw std::runtime_error("TextureManager::CreateTexture(...) failed. Cubemap faces must be square for: " + textureAsset.textureName);

		// Create texture from imageData:
		if (textureAsset.textureType == emberCommon::TextureType::texture2d)
		{
			emberBackendInterface::ITexture* pITexture = GpuResourceFactory::CreateTexture2d(imageData.width, imageData.height, textureAsset.format, textureAsset.usage, emberCommon::TextureImageCountMode::single, imageData.pixels.data());
			return std::unique_ptr<TextureResource>(new Texture2dResource(textureAsset.textureName, pITexture));
		}
		emberBackendInterface::ITexture* pITexture = GpuResourceFactory::CreateTextureCube(imageData.width, imageData.height, textureAsset.format, textureAsset.usage, emberCommon::TextureImageCountMode::single, imageData.pixels.data());
		return std::unique_ptr<TextureResource>(new TextureCubeResource(textureAsset.textureName, pITexture));
	}



	// Explicit template instantiations:
	//template Texture1d TextureManager::GetTexture<Texture1d>(const std::string& name);
	template EMBER_CORE_API Texture2d TextureManager::GetTexture<Texture2d>(const std::string& name);
	template EMBER_CORE_API Texture3d TextureManager::GetTexture<Texture3d>(const std::string& name);
	template EMBER_CORE_API TextureCube TextureManager::GetTexture<TextureCube>(const std::string& name);
}