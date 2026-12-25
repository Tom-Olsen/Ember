#pragma once
#include "emberCoreExport.h"
#include "texture.h"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>



// Forward declarations:
namespace emberAssetLoader
{
    struct TextureAsset;
}



namespace emberCore
{
	// Forward declarations:
    class Core;



    class EMBER_CORE_API TextureManager
    {
		// Friends:
        friend class Core;

    private: // Members:
		static bool s_isInitialized;
        static std::unordered_map<std::string, std::unique_ptr<TextureResource>> s_textures;

    public: // Methods:
        // Asset loading:
        static void LoadTextureAssets(const std::filesystem::path& directoryPath);

        // Getters:
        static Texture GetTexture(const std::string& name);
        template<typename T>
        static T GetTexture(const std::string& name);
        static Texture TryGetTexture(const std::string& name);

        // Deleter:
        static void DeleteTexture(const std::string& name);

        // Debugging:
        static void Print();

    private: // Methods:
        // Initialization/Cleanup:
        static void Init();
        static void Clear();

        // Asset creation:
        static std::unique_ptr<TextureResource> CreateTexture(const emberAssetLoader::TextureAsset& textureAsset);

        // Delete all constructors:
        TextureManager() = delete;
        TextureManager(const TextureManager&) = delete;
        TextureManager& operator=(const TextureManager&) = delete;
        TextureManager(TextureManager&&) = delete;
        TextureManager& operator=(TextureManager&&) = delete;
        ~TextureManager() = delete;
    };
}