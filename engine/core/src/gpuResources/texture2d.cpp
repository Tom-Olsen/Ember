#include "texture2d.h"
#include "gpuResourceFactory.h"
#include "imageLoader.h"
#include "iTexture.h"
#include "logger.h"
#include <cstddef>
#include <span>
#include <stdexcept>



namespace emberCore
{
	// Public methods:
	// Constructor/Destructor:
	Texture2dResource::Texture2dResource() = default;
	Texture2dResource::Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode)
		: Texture2dResource(name, GpuResourceFactory::CreateTexture2d(width, height, format, usage, imageCountMode, nullptr))
	{

	}
	Texture2dResource::Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture2dResource(name, width, height, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture2dResource: TextureUsage = 'renderTarget' does not support loading from float data. Ignoring data.");
		else
			SetData(data);
	}
	Texture2dResource::Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture2dResource(name, width, height, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture2dResource: TextureUsage = 'renderTarget' does not support loading from Float2 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture2dResource::Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture2dResource(name, width, height, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture2dResource: TextureUsage = 'renderTarget' does not support loading from Float3 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture2dResource::Texture2dResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture2dResource(name, width, height, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture2dResource: TextureUsage = 'renderTarget' does not support loading from Float4 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture2dResource::Texture2dResource(const std::string& name, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, const std::filesystem::path& path, emberCommon::TextureImageCountMode imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			throw std::runtime_error("Texture2dResource: TextureUsage = 'renderTarget' does not support loading from path.");

		emberAssetLoader::ImageData imageData = emberAssetLoader::ImageLoader::LoadFile(path, format.channels);
		*this = Texture2dResource(name, GpuResourceFactory::CreateTexture2d(imageData.width, imageData.height, format, usage, imageCountMode, nullptr));
		SetRawData(std::as_bytes(std::span(imageData.pixels)));
	}
	Texture2dResource::~Texture2dResource() = default;



	// Private methods:
	Texture2dResource::Texture2dResource(const std::string& name, emberBackendInterface::ITexture* pITexture)
		: TextureResource(name, pITexture)
	{

	}
}