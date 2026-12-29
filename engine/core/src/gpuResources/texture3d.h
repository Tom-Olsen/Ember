#pragma once
#include "texture.h"
#include "commonTextureFormat.h"
#include "commonTextureUsage.h"
#include "emberCoreExport.h"
#include <span>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class Texture3dResource;
	using Texture3d = ResourceHandle<Texture3dResource>;



	class EMBER_CORE_API Texture3dResource : public TextureResource
	{
	public: // methods:
		// Constructor/Destructor:
		Texture3dResource();
		Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode = emberCommon::TextureImageCountMode::single);
		// Needs a assetLoader 3d file format implementation.
        //Texture3dResource(const std::string& name, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, const std::filesystem::path& path);
		~Texture3dResource();

		// Non-copyable:
		Texture3dResource(const Texture3dResource&) = delete;
		Texture3dResource& operator=(const Texture3dResource&) = delete;

		// Movable:
		Texture3dResource(Texture3dResource&& other) noexcept = default;
		Texture3dResource& operator=(Texture3dResource&& other) noexcept = default;

		// Copy:
		Texture3dResource Copy(const std::string& name = "") const;
	private: // Methods:
		Texture3dResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage);	// takes ownership of pITexture
	};
}