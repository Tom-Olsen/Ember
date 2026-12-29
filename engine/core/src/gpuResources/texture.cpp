#include "texture.h"
#include "assetLibrary.h"
#include "gpuResourceFactory.h"
#include "iTexture.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>



namespace emberCore
{
	// Public methods:
	// Destructor:
	TextureResource::~TextureResource()
	{
		// Queued draw calls may still reference the backend texture:
		if (m_pITexture)
			GpuResourceFactory::RetireTexture(m_pITexture.release());
	}



	// Getters:
	Texture TextureResource::GetHandle() &
	{
		return m_lifetime.GetHandle(*this);
	}
	const emberCommon::AssetId& TextureResource::GetAssetId() const
	{
		return m_assetId;
	}
	const std::string& TextureResource::GetName() const
	{
		return m_name;
	}
	uint32_t TextureResource::GetWidth() const
	{
		return GetInterfaceHandle()->GetWidth();
	}
	uint32_t TextureResource::GetHeight() const
	{
		return GetInterfaceHandle()->GetHeight();
	}
	uint32_t TextureResource::GetDepth() const
	{
		return GetInterfaceHandle()->GetDepth();
	}
	uint32_t TextureResource::GetChannels() const
	{
		return GetInterfaceHandle()->GetChannels();
	}
	const emberCommon::TextureFormat TextureResource::GetFormat() const
	{
		return GetInterfaceHandle()->GetTextureFormat();
	}
	emberCommon::TextureImageCountMode TextureResource::GetImageCountMode() const
	{
		return GetInterfaceHandle()->GetImageCountMode();
	}
	emberCommon::TextureUsage TextureResource::GetUsage() const
	{
		return m_usage;
	}
	bool TextureResource::IsEmpty() const
	{
		// Backend pointer must be looked up via method, as it can be overloaded, e.g:
		// Renderer textures are owned by the backend, so m_pITexture is null for them.
		return TryGetInterfaceHandle() == nullptr;
	}



	// Setters:
	void TextureResource::SetName(const std::string& name)
	{
		// The owning library validates the name and updates its lookup:
		if (m_pAssetLibrary != nullptr)
			m_pAssetLibrary->RenameTexture(*this, name);
		else
			ApplyName(name);
	}
	void TextureResource::SetData(std::span<const float> data)
	{
		std::vector<std::byte> bytes = ConvertToTextureFormat(data, 1);
		SetRawData(bytes);
	}
	void TextureResource::SetData(std::span<const Float2> data)
	{
		static_assert(sizeof(Float2) == 2 * sizeof(float));
		std::span<const float> floatData(reinterpret_cast<const float*>(data.data()), 2 * data.size());
		std::vector<std::byte> bytes = ConvertToTextureFormat(floatData, 2);
		SetRawData(bytes);
	}
	void TextureResource::SetData(std::span<const Float3> data)
	{
		static_assert(sizeof(Float3) == 3 * sizeof(float));
		std::span<const float> floatData(reinterpret_cast<const float*>(data.data()), 3 * data.size());
		std::vector<std::byte> bytes = ConvertToTextureFormat(floatData, 3);
		SetRawData(bytes);
	}
	void TextureResource::SetData(std::span<const Float4> data)
	{
		static_assert(sizeof(Float4) == 4 * sizeof(float));
		std::span<const float> floatData(reinterpret_cast<const float*>(data.data()), 4 * data.size());
		std::vector<std::byte> bytes = ConvertToTextureFormat(floatData, 4);
		SetRawData(bytes);
	}
	void TextureResource::SetRawData(std::span<const std::byte> data)
	{
		uint64_t byteCount = GetTexelCount() * GetChannels() * GetFormat().bytesPerChannel;
		std::vector<std::byte> bytes(byteCount);
		uint64_t copyByteCount = std::min<uint64_t>(byteCount, data.size());
		if (copyByteCount > 0)
			std::memcpy(bytes.data(), data.data(), copyByteCount);
		GetInterfaceHandle()->SetData(bytes.data());
	}



	// Protected methods:
	// Constructors:
	TextureResource::TextureResource() = default;
	TextureResource::TextureResource(const std::string& name, emberBackendInterface::ITexture* pITexture, emberCommon::TextureUsage usage)
		: m_name(name), m_usage(usage), m_pITexture(pITexture)
	{
		if (m_pITexture)
			m_pITexture->SetDebugName(name);
	}



	// Movable: (protected to prevent slicing)
	TextureResource::TextureResource(TextureResource&& other) noexcept
		: m_name(other.m_name), m_usage(other.m_usage), m_pITexture(std::move(other.m_pITexture))
	{
		m_lifetime.TransferFrom(other.m_lifetime, *this);
	}
	TextureResource& TextureResource::operator=(TextureResource&& other) noexcept
	{
		if (this == &other)
			return *this;

		if (m_pITexture)
			GpuResourceFactory::RetireTexture(m_pITexture.release());
		m_usage = other.m_usage;
		m_pITexture = std::move(other.m_pITexture);
		ApplyName(m_pAssetLibrary != nullptr ? m_name : other.m_name);	// assets keep the name their library knows
		m_lifetime.TransferFrom(other.m_lifetime, *this);
		return *this;
	}



	// Copy:
	void TextureResource::CopyContentTo(TextureResource& destination) const
	{
		GetInterfaceHandle()->CopyTo(*destination.GetInterfaceHandle());
	}



	// Data conversion:
	uint64_t TextureResource::GetTexelCount() const
	{
		return static_cast<uint64_t>(GetWidth()) * GetHeight() * GetDepth();
	}
	std::vector<std::byte> TextureResource::ConvertToTextureFormat(std::span<const float> data, uint32_t sourceChannels) const
	{
		emberCommon::TextureFormat format = GetFormat();
		uint64_t texelCount = GetTexelCount();
		std::vector<std::byte> bytes(texelCount * format.channels * format.bytesPerChannel);
		uint64_t offset = 0;

        // Unsigned integer formats:
		if (emberCommon::IsUnsignedIntegerFormat(format.flag))
		{
			double maxValue = MaxUnsignedValue(format.bytesPerChannel);
			for (uint64_t texel = 0; texel < texelCount; texel++)
			{
				for (uint32_t channel = 0; channel < format.channels; channel++)
				{
					float sourceValue = GetSourceValue(data, texel, channel, sourceChannels);
					if (emberCommon::IsSrgbFormat(format.flag))
					    sourceValue = LinearToSrgb(sourceValue);
					double normalized = std::clamp(static_cast<double>(sourceValue), 0.0, 1.0);
					uint64_t value = static_cast<uint64_t>(normalized * maxValue + 0.5); // +0.5 for rounding up.

					if (format.bytesPerChannel == 1)
						WriteValue(bytes, offset, static_cast<uint8_t>(value));
					else if (format.bytesPerChannel == 2)
						WriteValue(bytes, offset, static_cast<uint16_t>(value));
					else if (format.bytesPerChannel == 4)
						WriteValue(bytes, offset, static_cast<uint32_t>(value));
					else if (format.bytesPerChannel == 8)
						WriteValue(bytes, offset, static_cast<uint64_t>(value));
				}
			}
			return bytes;
        }

	    // Signed integer formats:
		if (emberCommon::IsSignedIntegerFormat(format.flag))
		{
			double absMinValue = std::abs(static_cast<double>(MinSignedValue(format.bytesPerChannel)));
			double maxValue = static_cast<double>(MaxSignedValue(format.bytesPerChannel));
			for (uint64_t texel = 0; texel < texelCount; texel++)
			{
				for (uint32_t channel = 0; channel < format.channels; channel++)
				{
					float sourceValue = GetSourceValue(data, texel, channel, sourceChannels);
					double normalized = std::clamp(static_cast<double>(sourceValue), -1.0, 1.0);
					int64_t value = normalized < 0.0 ? static_cast<int64_t>(normalized * absMinValue - 0.5) : static_cast<int64_t>(normalized * maxValue + 0.5);

					if (format.bytesPerChannel == 1)
						WriteValue(bytes, offset, static_cast<int8_t>(value));
					else if (format.bytesPerChannel == 2)
						WriteValue(bytes, offset, static_cast<int16_t>(value));
					else if (format.bytesPerChannel == 4)
						WriteValue(bytes, offset, static_cast<int32_t>(value));
					else if (format.bytesPerChannel == 8)
						WriteValue(bytes, offset, static_cast<int64_t>(value));
				}
			}
			return bytes;
		}

        // Float formats:
		if (emberCommon::IsFloatFormat(format.flag))
		{
			for (uint64_t texel = 0; texel < texelCount; texel++)
			{
				for (uint32_t channel = 0; channel < format.channels; channel++)
				{
					float sourceValue = GetSourceValue(data, texel, channel, sourceChannels);

					if (format.bytesPerChannel == 2)
						WriteValue(bytes, offset, FloatToHalf(sourceValue));
					else if (format.bytesPerChannel == 4)
						WriteValue(bytes, offset, sourceValue);
					else if (format.bytesPerChannel == 8)
						WriteValue(bytes, offset, static_cast<double>(sourceValue));
				}
			}
			return bytes;
		}
		throw std::runtime_error("TextureResource::ConvertToTextureFormat(...) failed. Unsupported texture format: " + std::string(emberCommon::FormatFlagToString(format.flag)));
	}



    // Private methods:
	// Backend access:
	emberBackendInterface::ITexture* TextureResource::TryGetInterfaceHandle() const
	{
		return m_pITexture.get();
	}
	emberBackendInterface::ITexture* TextureResource::GetInterfaceHandle() const
	{
		emberBackendInterface::ITexture* pITexture = TryGetInterfaceHandle();
		if (pITexture == nullptr)
			throw std::runtime_error("TextureResource::GetInterfaceHandle() failed. Texture has no backend texture.");
		return pITexture;
	}



	// Naming:
	void TextureResource::ApplyName(const std::string& name)
	{
		m_name = name;
		if (m_pITexture)
			m_pITexture->SetDebugName(name);
	}



	// Data conversion helpers:
	double TextureResource::MaxUnsignedValue(uint32_t bytesPerChannel)
	{
		switch (bytesPerChannel)
		{
			case 1: return static_cast<double>(std::numeric_limits<uint8_t>::max());
			case 2: return static_cast<double>(std::numeric_limits<uint16_t>::max());
			case 4: return static_cast<double>(std::numeric_limits<uint32_t>::max());
			case 8: return static_cast<double>(std::numeric_limits<uint64_t>::max());
			default: throw std::runtime_error("TextureResource::MaxUnsignedValue(...) failed. Unsupported unsigned texture format channel size.");
		}
	}
	int64_t TextureResource::MinSignedValue(uint32_t bytesPerChannel)
	{
		switch (bytesPerChannel)
		{
			case 1: return static_cast<int64_t>(std::numeric_limits<int8_t>::min());
			case 2: return static_cast<int64_t>(std::numeric_limits<int16_t>::min());
			case 4: return static_cast<int64_t>(std::numeric_limits<int32_t>::min());
			case 8: return static_cast<int64_t>(std::numeric_limits<int64_t>::min());
			default: throw std::runtime_error("TextureResource::MinSignedValue(...) failed. Unsupported signed texture format channel size.");
		}
	}
	int64_t TextureResource::MaxSignedValue(uint32_t bytesPerChannel)
	{
		switch (bytesPerChannel)
		{
			case 1: return static_cast<int64_t>(std::numeric_limits<int8_t>::max());
			case 2: return static_cast<int64_t>(std::numeric_limits<int16_t>::max());
			case 4: return static_cast<int64_t>(std::numeric_limits<int32_t>::max());
			case 8: return static_cast<int64_t>(std::numeric_limits<int64_t>::max());
			default: throw std::runtime_error("TextureResource::MaxSignedValue(...) failed. Unsupported signed texture format channel size.");
		}
	}
	float TextureResource::LinearToSrgb(float value)
	{
		value = std::clamp(value, 0.0f, 1.0f);
        float sRGBLo = 12.92f * value;
        float sRGBHi = 1.055f * math::Pow(value, 1.0f / 2.4f) - 0.055f;
        return (value <= 0.0031308f) ? sRGBLo : sRGBHi;
	}
	float TextureResource::GetSourceValue(std::span<const float> data, uint64_t texel, uint32_t channel, uint32_t sourceChannels)
	{
		uint64_t sourceIndex = texel * sourceChannels + channel;
		if (channel < sourceChannels && sourceIndex < data.size())
			return data[sourceIndex];
		return channel == 3 ? 1.0f : 0.0f;
	}
	template<typename T>
	void TextureResource::WriteValue(std::vector<std::byte>& bytes, uint64_t& offset, T value)
	{
		std::memcpy(bytes.data() + offset, &value, sizeof(T));
		offset += sizeof(T);
	}
    uint16_t TextureResource::FloatToHalf(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        uint32_t sign = (bits >> 16) & 0x8000;
        uint32_t exponent = (bits >> 23) & 0xff;
        uint32_t mantissa = bits & 0x7fffff;

        // NaN or Inf:
        if (exponent == 0xff)
        {
            if (mantissa == 0)
                return static_cast<uint16_t>(sign | 0x7c00); // inf.
            // Preserve some NaN payload, ensure mantissa is non-zero:
            uint16_t nanMantissa = static_cast<uint16_t>(mantissa >> 13);
            if (nanMantissa == 0)
                nanMantissa = 1;
            return static_cast<uint16_t>(sign | 0x7c00 | nanMantissa);
        }

        int32_t halfExponent = static_cast<int32_t>(exponent) - 127 + 15;

        // Overflow -> Inf:
        if (halfExponent >= 31)
            return static_cast<uint16_t>(sign | 0x7c00);

        // Underflow / subnormal:
        if (halfExponent <= 0)
        {
            if (halfExponent < -10)
                return static_cast<uint16_t>(sign); // too small -> signed zero.

            mantissa |= 0x800000; // restore implicit leading 1.
            uint32_t shift = static_cast<uint32_t>(14 - halfExponent);
            uint32_t halfMantissa = mantissa >> shift;

            // Round to nearest:
            uint32_t roundBit = (mantissa >> (shift - 1)) & 1;
            halfMantissa += roundBit;
            return static_cast<uint16_t>(sign | halfMantissa);
        }

        // Normal half:
        uint32_t halfMantissa = mantissa >> 13;

        // Round to nearest, ties not perfectly even but good enough for texture use:
        if (mantissa & 0x1000)
        {
            halfMantissa++;
            if (halfMantissa == 0x400)
            {
                halfMantissa = 0;
                halfExponent++;
                if (halfExponent >= 31)
                    return static_cast<uint16_t>(sign | 0x7c00);
            }
        }

        return static_cast<uint16_t>(sign | (static_cast<uint32_t>(halfExponent) << 10) | halfMantissa);
    }
}