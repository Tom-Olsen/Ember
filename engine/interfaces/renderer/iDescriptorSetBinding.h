#pragma once
#include "emberMath.h"
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>






namespace emberBackendInterface
{
    // Forward declarations:
    class ITexture;
    class IBuffer;



    class IDescriptorSetBinding
    {
    public: // Methods:
        // Virtual destructor for v-table:
        virtual ~IDescriptorSetBinding() = default;

		// Copy:
        virtual std::unique_ptr<IDescriptorSetBinding> GetCopy() const = 0;

        //virtual void SetSampler(const std::string& name, vulkanRendererBackend::Sampler* pSampler) = 0;
        virtual void SetTexture(const std::string& name, ITexture* pTexture2d) = 0;
        virtual void SetBuffer(const std::string& name, IBuffer* pStorageBuffer) = 0;

        // Resource replacement:
        // Replaces each bound resource that is a key of the map by its value. A nullptr value restores the default binding.
        virtual void ReplaceTextures(const std::unordered_map<ITexture*, ITexture*>& replacements) = 0;
        virtual void ReplaceBuffers(const std::unordered_map<IBuffer*, IBuffer*>& replacements) = 0;

        // Setters:
		// Simple members:
        virtual void SetInt(const std::string& bufferName, const std::string& memberName, int value) = 0;
        virtual void SetBool(const std::string& bufferName, const std::string& memberName, bool value) = 0;
        virtual void SetFloat(const std::string& bufferName, const std::string& memberName, float value) = 0;
        virtual void SetFloat2(const std::string& bufferName, const std::string& memberName, const Float2& value) = 0;
        virtual void SetFloat3(const std::string& bufferName, const std::string& memberName, const Float3& value) = 0;
        virtual void SetFloat4(const std::string& bufferName, const std::string& memberName, const Float4& value) = 0;
        virtual void SetFloat4x4(const std::string& bufferName, const std::string& memberName, const Float4x4& value) = 0;
		// Array members:
        virtual void SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, int value) = 0;
        virtual void SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, bool value) = 0;
        virtual void SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, float value) = 0;
        virtual void SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float2& value) = 0;
        virtual void SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float3& value) = 0;
        virtual void SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4& value) = 0;
        virtual void SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4x4& value) = 0;
		// Array of structs members:
        virtual void SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, int value) = 0;
        virtual void SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, bool value) = 0;
        virtual void SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, float value) = 0;
        virtual void SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float2& value) = 0;
        virtual void SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float3& value) = 0;
        virtual void SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4& value) = 0;
        virtual void SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4x4& value) = 0;
		// Array of arrays members:
        virtual void SetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, int value) = 0;
        virtual void SetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, bool value) = 0;
        virtual void SetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, float value) = 0;
        virtual void SetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float2& value) = 0;
        virtual void SetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float3& value) = 0;
        virtual void SetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4& value) = 0;
        virtual void SetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4x4& value) = 0;

        // Getters:
        virtual uint64_t GetGeneration() const = 0;
        virtual bool HasBinding(const std::string& name) const = 0;
		// Simple members:
        virtual int GetInt(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual bool GetBool(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual float GetFloat(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual Float2 GetFloat2(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual Float3 GetFloat3(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual Float4 GetFloat4(const std::string& bufferName, const std::string& memberName) const = 0;
		virtual Float4x4 GetFloat4x4(const std::string& bufferName, const std::string& memberName) const = 0;
		// Array members:
		virtual int GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual bool GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual float GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual Float2 GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual Float3 GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual Float4 GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		virtual Float4x4 GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const = 0;
		// Array of structs members:
		virtual int GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual bool GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual float GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual Float2 GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual Float3 GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual Float4 GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		virtual Float4x4 GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const = 0;
		// Array of arrays members:
		virtual int GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual bool GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual float GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual Float2 GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual Float3 GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual Float4 GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;
		virtual Float4x4 GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const = 0;

        // Debugging:
        virtual void Print() const = 0;
        virtual void PrintMaps() const = 0;
    };
}