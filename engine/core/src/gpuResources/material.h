#pragma once
#include "commonAssetId.h"
#include "commonCullMode.h"
#include "commonMaterialCloneInfo.h"
#include "commonMaterialPass.h"
#include "emberCoreExport.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include "shader.h"
#include <memory>
#include <string>



// Forward decleration:
namespace emberBackendInterface
{
	class IMaterial;
}



namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class MaterialResource;
	class ResourceMap;
	class ShadowMaterialResource;
	using Material = ResourceHandle<MaterialResource>;
	using ShadowMaterial = ResourceHandle<ShadowMaterialResource>;



	// Base class of all material owners. Derived materials share its resource registry.
	class EMBER_CORE_API MaterialResource : public Shader
	{
		// Friends:
		friend class AssetLibrary;
		friend class CallProperties;
		friend class DeferredMaterialResource;
		friend class ForwardMaterialResource;
		friend class Renderer;
		friend class ResourceMap;

	public: // Types:
		using ResourceFamily = MaterialResource;

	private: // Members:
		AssetLibrary* m_pAssetLibrary = nullptr;	// owning library or nullptr, stays with the library slot on move
		emberCommon::AssetId m_assetId;				// assigned by the owning library, stays with the library slot on move
		std::string m_name;
		std::unique_ptr<emberBackendInterface::IMaterial> m_pIMaterial;
		ShadowMaterial m_shadowMaterial;	// an empty or expired handle means the default shadow material.
		bool m_isMutable = true;
		ResourceRegistry<MaterialResource>::Lifetime m_lifetime;

	public: // Methods:
		// Destructor:
		virtual ~MaterialResource();

		// Non-copyable:
		MaterialResource(const MaterialResource&) = delete;
		MaterialResource& operator=(const MaterialResource&) = delete;

		// Getters:
		Material GetHandle() &;	// only callable by l-value materials.
		const emberCommon::AssetId& GetAssetId() const;	// invalid if the material is not owned by an AssetLibrary
		const std::string& GetName() const;
		emberCommon::MaterialPass GetMaterialPass() const;
		emberCommon::CullMode GetCullMode() const;
		ShadowMaterial GetShadowMaterial() const;	// empty for materials that are not drawn on surfaces.
		bool IsEmpty() const;

		// Debugging:
		void Print() const;

	protected: // Methods:
		// Constructors:
		MaterialResource();
		MaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable);
		MaterialResource(const MaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name);	// an empty name keeps the name of the source.

		// Movable: (protected to prevent slicing)
		MaterialResource(MaterialResource&& other) noexcept;
		MaterialResource& operator=(MaterialResource&& other) noexcept;

		// Backend access:
		emberBackendInterface::IMaterial* TryGetInterfaceHandle() const;
		emberBackendInterface::IMaterial* TryGetMutableInterfaceHandle() const;
		emberBackendInterface::IMaterial* GetInterfaceHandle() const;
		emberBackendInterface::IDescriptorSetBinding* TryGetShaderDescriptorSetBinding() const override;

	private: // Methods:
		// Copy:
		void RemapReferences(const ResourceMap& resourceMap);
	};
}