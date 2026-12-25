#pragma once
#include "material.h"
#include "emberCoreExport.h"
#include <memory>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class ShadowMaterialResource;
	using ShadowMaterial = ResourceHandle<ShadowMaterialResource>;



	// Material used to draw a surface into the shadow maps.
	class EMBER_CORE_API ShadowMaterialResource : public MaterialResource
	{
		// Friends:
		friend class MaterialManager;

	public: // Methods:
		// Constructor/Destructor:
		ShadowMaterialResource();
		~ShadowMaterialResource() override;

		// Non-copyable:
		ShadowMaterialResource(const ShadowMaterialResource&) = delete;
		ShadowMaterialResource& operator=(const ShadowMaterialResource&) = delete;

		// Movable:
		ShadowMaterialResource(ShadowMaterialResource&& other) noexcept;
		ShadowMaterialResource& operator=(ShadowMaterialResource&& other) noexcept;

		// Copy:
		ShadowMaterialResource Copy(const std::string& name = "") const;	// an empty name keeps the name of the source.

	private: // Methods:
		// Constructors:
		ShadowMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable);
		ShadowMaterialResource(const ShadowMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name);
	};
}