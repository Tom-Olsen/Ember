#pragma once
#include "commonAssetId.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include "shader.h"
#include <memory>
#include <string>



// Forward declarations:
namespace emberBackendInterface
{
	class IComputeShader;
	class IDescriptorSetBinding;
}



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class Compute;
	class ComputeShaderResource;
	using ComputeShader = ResourceHandle<ComputeShaderResource>;



	class EMBER_CORE_API ComputeShaderResource : public Shader
	{
		// Friends:
		friend class AssetLibrary;
		friend class Compute;

	public: // Types:
		using ResourceFamily = ComputeShaderResource;

	private: // Members:
		AssetLibrary* m_pAssetLibrary = nullptr;	// owning library or nullptr, stays with the library slot on move
		emberCommon::AssetId m_assetId;				// assigned by the owning library, stays with the library slot on move
		std::string m_name;
		std::unique_ptr<emberBackendInterface::IComputeShader> m_pIComputeShader;
		bool m_isMutable = true;
		ResourceRegistry<ComputeShaderResource>::Lifetime m_lifetime;

	public: // Methods:
		// Destructor:
		~ComputeShaderResource();

		// Non-copyable:
		ComputeShaderResource(const ComputeShaderResource&) = delete;
		ComputeShaderResource& operator=(const ComputeShaderResource&) = delete;

		// No move assignment:
		ComputeShaderResource& operator=(ComputeShaderResource&& other) = delete;

		// Getters:
		ComputeShader GetHandle() &;	// only callable by l-value compute shaders.
		const emberCommon::AssetId& GetAssetId() const;	// invalid if the compute shader is not owned by an AssetLibrary
		const std::string& GetName() const;
		Uint3 GetBlockSize() const;
		bool IsEmpty() const;

		// Debugging:
		void Print() const;

	private: // Methods:
		// Constructor: (only constructable by AssetLibrary)
		ComputeShaderResource(const std::string& name, std::unique_ptr<emberBackendInterface::IComputeShader> pIComputeShader, bool isMutable);

		// Movable: (only movable by AssetLibrary)
		ComputeShaderResource(ComputeShaderResource&& other) noexcept;

		// Backend access:
		emberBackendInterface::IComputeShader* TryGetInterfaceHandle() const;
		emberBackendInterface::IComputeShader* GetInterfaceHandle() const;
		emberBackendInterface::IDescriptorSetBinding* TryGetShaderDescriptorSetBinding() const override;
	};
}