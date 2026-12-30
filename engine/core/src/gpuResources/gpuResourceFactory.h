#pragma once
#include "commonBufferUsage.h"
#include "commonComputeShaderCreateInfo.h"
#include "commonMaterialCloneInfo.h"
#include "commonMaterialCreateInfo.h"
#include "commonMaterialShaderCreateInfo.h"
#include "commonTextureFormat.h"
#include "commonTextureImageCountMode.h"
#include "commonTextureUsage.h"
#include "emberCoreExport.h"
#include <cstdint>



// Forward declarations:
namespace emberBackendInterface
{
	class IBuffer;
	class IComputeShader;
	class IDescriptorSetBinding;
	class IGpuResourceFactory;
	class IMaterial;
	class IMaterialShader;
	class IMesh;
	class ITexture;
}



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class BufferResource;
	class CallProperties;
	class ComputeShaderResource;
	class Core;
	class InstanceBufferResource;
	class MaterialResource;
	class MaterialShaderManager;
	class MeshResource;
	class Renderer;
	class Texture2dResource;
	class Texture3dResource;
	class TextureCubeResource;
	class TextureResource;



	class EMBER_CORE_API GpuResourceFactory
	{
		// Friends:
		friend class AssetLibrary;
		friend class BufferResource;
		friend class CallProperties;
		friend class ComputeShaderResource;
		friend class Core;
		friend class InstanceBufferResource;
		friend class MaterialResource;
		friend class MaterialShaderManager;
		friend class MeshResource;
		friend class Renderer;
		friend class Texture2dResource;
		friend class Texture3dResource;
		friend class TextureCubeResource;
		friend class TextureResource;

	private: // Members:
		static bool s_isInitialized;
		static emberBackendInterface::IGpuResourceFactory* s_pIGpuResourceFactory;

	private: // Methods:
		// Initialization/Cleanup:
		static void Init(emberBackendInterface::IGpuResourceFactory* pGpuResourceFactory);
		static void Clear();

		// Creation:
		static emberBackendInterface::IComputeShader* CreateComputeShader(const emberCommon::ComputeShaderCreateInfo& createInfo);
		static emberBackendInterface::IComputeShader* CloneComputeShader(emberBackendInterface::IComputeShader* pSourceComputeShader);
		static emberBackendInterface::IMaterialShader* CreateMaterialShader(const emberCommon::MaterialShaderCreateInfo& createInfo);
		static emberBackendInterface::IMaterial* CreateMaterial(emberBackendInterface::IMaterialShader* pMaterialShader, const emberCommon::MaterialCreateInfo& createInfo);
		static emberBackendInterface::IMaterial* CloneMaterial(emberBackendInterface::IMaterial* pSourceMaterial, const emberCommon::MaterialCloneInfo& cloneInfo);
		static emberBackendInterface::IBuffer* CreateBuffer(uint32_t count, uint32_t elementSize, emberCommon::BufferUsage usage);
		static emberBackendInterface::IBuffer* CreateInstanceBuffer(uint32_t count);
		static emberBackendInterface::ITexture* CreateTexture2d(int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode, void* data);
		static emberBackendInterface::ITexture* CreateTexture3d(int width, int height, int depth, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode, void* data);
		static emberBackendInterface::ITexture* CreateTextureCube(int width, int height, const emberCommon::TextureFormat& format, emberCommon::TextureUsage usage, emberCommon::TextureImageCountMode imageCountMode, void* data);
		static emberBackendInterface::IMesh* CreateMesh();
		static emberBackendInterface::IDescriptorSetBinding* CreateDrawCallDescriptorSetBinding(emberBackendInterface::IMaterial* pMaterial);

		// Retirement:
		static void RetireBuffer(emberBackendInterface::IBuffer* pIBuffer);
		static void RetireComputeShader(emberBackendInterface::IComputeShader* pComputeShader);
		static void RetireMaterial(emberBackendInterface::IMaterial* pMaterial);
		static void RetireMaterialShader(emberBackendInterface::IMaterialShader* pMaterialShader);
		static void RetireMesh(emberBackendInterface::IMesh* pIMesh);
		static void RetireTexture(emberBackendInterface::ITexture* pITexture);

		// Delete all constructors:
		GpuResourceFactory() = delete;
		GpuResourceFactory(const GpuResourceFactory&) = delete;
		GpuResourceFactory& operator=(const GpuResourceFactory&) = delete;
		GpuResourceFactory(GpuResourceFactory&&) = delete;
		GpuResourceFactory& operator=(GpuResourceFactory&&) = delete;
		~GpuResourceFactory() = delete;
	};
}