#pragma once
#include "texture.h"
#include "commonTextureFormat.h"
#include "commonTextureUsage.h"
#include "emberCoreExport.h"
#include <filesystem>
#include <span>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class TextureCubeResource;
	using TextureCube = ResourceHandle<TextureCubeResource>;



	class EMBER_CORE_API TextureCubeResource : public TextureResource
	{
		// Friends:
		friend class AssetLibrary;

	public: // methods:
		// Constructor/Destructor:
		TextureCubeResource();
		TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		TextureCubeResource(const std::string& name, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, const std::filesystem::path& path, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		~TextureCubeResource();

		// Non-copyable:
		TextureCubeResource(const TextureCubeResource&) = delete;
		TextureCubeResource& operator=(const TextureCubeResource&) = delete;

		// Movable:
		TextureCubeResource(TextureCubeResource&& other) noexcept = default;
		TextureCubeResource& operator=(TextureCubeResource&& other) noexcept = default;

		// Copy:
		TextureCubeResource Copy(const std::string& name = "") const;

	private: // Methods:
		// Data conversion:
		uint64_t GetTexelCount() const override;	// counts all six faces

		// Constructor:
		TextureCubeResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage);	// takes ownership of pITexture
	};
}