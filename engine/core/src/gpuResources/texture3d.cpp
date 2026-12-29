#include "texture3d.h"
#include "gpuResourceFactory.h"
#include "iTexture.h"
#include "logger.h"



namespace emberCore
{
	// Public methods:
	// Constructor/Destructor:
	Texture3dResource::Texture3dResource() = default;
	Texture3dResource::Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode)
		: Texture3dResource(name, GpuResourceFactory::CreateTexture3d(width, height, depth, format, usage, imageCountMode, nullptr), usage)
	{

	}
	Texture3dResource::Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const float> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture3dResource(name, width, height, depth, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture3dResource: TextureUsage = 'renderTarget' does not support loading from float data. Ignoring data.");
		else
			SetData(data);
	}
	Texture3dResource::Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float2> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture3dResource(name, width, height, depth, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture3dResource: TextureUsage = 'renderTarget' does not support loading from Float2 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture3dResource::Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float3> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture3dResource(name, width, height, depth, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture3dResource: TextureUsage = 'renderTarget' does not support loading from Float3 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture3dResource::Texture3dResource(const std::string& name, int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, std::span<const Float4> data, emberCommon::TextureImageCountMode imageCountMode)
		: Texture3dResource(name, width, height, depth, format, usage, imageCountMode)
	{
		if (usage == emberCommon::TextureUsage::renderTarget)
			LOG_WARN("Texture3dResource: TextureUsage = 'renderTarget' does not support loading from Float4 data. Ignoring data.");
		else
			SetData(data);
	}
	Texture3dResource::~Texture3dResource() = default;



	// Copy: (gpu copy of the content into a new texture)
	Texture3dResource Texture3dResource::Copy(const std::string& name) const
	{
		if (IsEmpty())
			return {};

		Texture3dResource copy(name.empty() ? GetName() : name, GetWidth(), GetHeight(), GetDepth(), GetFormat(), GetUsage(), GetImageCountMode());
		CopyContentTo(copy);
		return copy;
	}



	// Private methods:
	Texture3dResource::Texture3dResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage)
		: TextureResource(name, pITexture, usage)
	{

	}
}