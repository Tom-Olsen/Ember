#include "textureCube.h"
#include "gpuResourceFactory.h"
#include "imageLoader.h"
#include "iTexture.h"
#include <span>



namespace emberCore
{
	// Public methods:
	// Constructor/Destructor:
	TextureCubeResource::TextureCubeResource() = default;
	TextureCubeResource::TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode)
		: TextureCubeResource(name, GpuResourceFactory::CreateTextureCube(width, height, format, usage, imageCountMode, nullptr))
	{

	}
	TextureCubeResource::TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode)
		: TextureCubeResource(name, width, height, format, usage, imageCountMode)
	{
		SetData(data);
	}
	TextureCubeResource::TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode)
		: TextureCubeResource(name, width, height, format, usage, imageCountMode)
	{
		SetData(data);
	}
	TextureCubeResource::TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode)
		: TextureCubeResource(name, width, height, format, usage, imageCountMode)
	{
		SetData(data);
	}
	TextureCubeResource::TextureCubeResource(const std::string& name, int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode)
		: TextureCubeResource(name, width, height, format, usage, imageCountMode)
	{
		SetData(data);
	}
	TextureCubeResource::TextureCubeResource(const std::string& name, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, const std::filesystem::path& path, emberCommon::TextureImageCountMode imageCountMode)
	{
		emberAssetLoader::ImageData imageData = emberAssetLoader::ImageLoader::LoadCubeFiles(path, format.channels, false);
		*this = TextureCubeResource(name, GpuResourceFactory::CreateTextureCube(imageData.width, imageData.height, format, usage, imageCountMode, nullptr));
		SetRawData(std::as_bytes(std::span(imageData.pixels)));
	}
	TextureCubeResource::~TextureCubeResource() = default;



	// Private methods:
	// Data conversion:
	uint64_t TextureCubeResource::GetTexelCount() const
	{
		return 6 * TextureResource::GetTexelCount();
	}



	// Constructor:
	TextureCubeResource::TextureCubeResource(const std::string& name, emberBackendInterface::ITexture* pITexture)
		: TextureResource(name, pITexture)
	{

	}
}