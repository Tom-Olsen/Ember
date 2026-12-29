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
	class Texture2dResource;
	using Texture2d = ResourceHandle<Texture2dResource>;



	class EMBER_CORE_API Texture2dResource : public TextureResource
	{
		// Friends:
		friend class AssetLibrary;

	public: // methods:
		// Constructor/Destructor:
		Texture2dResource();    // needed for array construction.
		Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture2dResource(const std::string& name, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, const std::filesystem::path& path, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		~Texture2dResource();

		// Non-copyable:
		Texture2dResource(const Texture2dResource&) = delete;
		Texture2dResource& operator=(const Texture2dResource&) = delete;

		// Movable:
		Texture2dResource(Texture2dResource&& other) noexcept = default;
		Texture2dResource& operator=(Texture2dResource&& other) noexcept = default;

		// Copy:
		Texture2dResource Copy(const std::string& name = "") const;

	protected: // Methods:
		// Constructor:
		Texture2dResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage);	// takes ownership of pITexture
	};
}