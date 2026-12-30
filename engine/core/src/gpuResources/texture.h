#pragma once
#include "commonAssetId.h"
#include "commonTextureFormat.h"
#include "commonTextureImageCountMode.h"
#include "commonTextureUsage.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <vector>



// Forward decleration:
namespace emberBackendInterface
{
	class ITexture;
}



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class TextureResource;
	using Texture = ResourceHandle<TextureResource>;



	// Base class of all texture owners. Derived textures share its resource registry.
	class EMBER_CORE_API TextureResource
	{
		// Friends:
		friend class AssetLibrary;
		friend class CallProperties;
		friend class Gui;
		friend class ResourceMap;
		friend class Shader;

	public: // Types:
		using ResourceFamily = TextureResource;

	private: // Members:
		std::string m_name;
		emberCommon::TextureUsage m_usage = emberCommon::TextureUsage::sample;
		std::unique_ptr<emberBackendInterface::ITexture> m_pITexture;
		ResourceRegistry<TextureResource>::Lifetime m_lifetime;
		AssetLibrary* m_pAssetLibrary = nullptr;	// owning library or nullptr, stays with the library slot on move
		emberCommon::AssetId m_assetId;				// assigned by the owning library, stays with the library slot on move

	public: // Methods:
		// Destructor:
		virtual ~TextureResource();

		// Non-copyable:
		TextureResource(const TextureResource&) = delete;
		TextureResource& operator=(const TextureResource&) = delete;

		// Getters:
		Texture GetHandle() &;	// only callable by l-value texture.
		const emberCommon::AssetId& GetAssetId() const;	// invalid if the texture is not owned by an AssetLibrary
		const std::string& GetName() const;
		uint32_t GetWidth() const;
		uint32_t GetHeight() const;
		uint32_t GetDepth() const;
		uint32_t GetChannels() const;
		const emberCommon::TextureFormat GetFormat() const;
		emberCommon::TextureImageCountMode GetImageCountMode() const;
		emberCommon::TextureUsage GetUsage() const;
		bool IsEmpty() const;

		// Setters:
		void SetName(const std::string& name);	// keeps the old name if the owning AssetLibrary rejects the new one
		void SetData(std::span<const float> data);
		void SetData(std::span<const Float2> data);
		void SetData(std::span<const Float3> data);
		void SetData(std::span<const Float4> data);
		void SetRawData(std::span<const std::byte> data);

	protected: // Methods:
		// Constructors:
		TextureResource();
		TextureResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage);	// takes ownership of pITexture

		// Movable: (protected to prevent slicing)
		TextureResource(TextureResource&& other) noexcept;
		TextureResource& operator=(TextureResource&& other) noexcept;

		// Copy:
		void CopyContentTo(TextureResource& destination) const;	
		// Data conversion:
		virtual uint64_t GetTexelCount() const;
		std::vector<std::byte> ConvertToTextureFormat(std::span<const float> data, uint32_t sourceChannels) const;

    private: // Methods:
		// Backend access:
		virtual emberBackendInterface::ITexture* TryGetInterfaceHandle() const;
		emberBackendInterface::ITexture* GetInterfaceHandle() const;

		// Naming:
		void ApplyName(const std::string& name);

		// Data conversion helpers:
        static double MaxUnsignedValue(uint32_t bytesPerChannel);
        static int64_t MinSignedValue(uint32_t bytesPerChannel);
        static int64_t MaxSignedValue(uint32_t bytesPerChannel);
        static float LinearToSrgb(float value);
	    static float GetSourceValue(std::span<const float> data, uint64_t texel, uint32_t channel, uint32_t sourceChannels);
	    template<typename T>
        static void WriteValue(std::vector<std::byte>& bytes, uint64_t& offset, T value);
        static uint16_t FloatToHalf(float value);
	};
}