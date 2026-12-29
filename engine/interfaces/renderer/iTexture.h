#pragma once
#include "commonTextureFormat.h"
#include "commonTextureImageCountMode.h"
#include <string>



namespace emberBackendInterface
{
    class ITexture
    {
    public: // Methods:
        // Virtual destructor for v-table:
        virtual ~ITexture() = default;

        // Getters:
        virtual uint32_t GetWidth() const = 0;
        virtual uint32_t GetHeight() const = 0;
        virtual uint32_t GetDepth() const = 0;
        virtual uint32_t GetChannels() const = 0;
        virtual const emberCommon::TextureFormat GetTextureFormat() const = 0;
        virtual emberCommon::TextureImageCountMode GetImageCountMode() const = 0;

        // Setters:
        virtual void SetData(void* data) = 0;

        // Data transfer:
        virtual void CopyTo(ITexture& destination) const = 0;

        // Debugging:
        virtual void SetDebugName(const std::string& name) = 0;
    };
}