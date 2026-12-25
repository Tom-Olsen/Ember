#pragma once
#include "material.h"
#include "commonCullMode.h"
#include "commonDeferredGeometryRenderState.h"
#include "emberCoreExport.h"
#include <cstdint>
#include <memory>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class DeferredMaterialResource;
	using DeferredMaterial = ResourceHandle<DeferredMaterialResource>;



	// Material for opaque surfaces, drawn in the deferred geometry pass.
	class EMBER_CORE_API DeferredMaterialResource : public MaterialResource
	{
		// Friends:
		friend class MaterialManager;

	public: // Methods:
		// Constructor/Destructor:
		DeferredMaterialResource();
		~DeferredMaterialResource() override;

		// Non-copyable:
		DeferredMaterialResource(const DeferredMaterialResource&) = delete;
		DeferredMaterialResource& operator=(const DeferredMaterialResource&) = delete;

		// Movable:
		DeferredMaterialResource(DeferredMaterialResource&& other) noexcept;
		DeferredMaterialResource& operator=(DeferredMaterialResource&& other) noexcept;

		// Copy:
		DeferredMaterialResource Copy(const std::string& name = "") const;	// an empty name keeps the name of the source.
		DeferredMaterialResource CopyWithDefaultBindings(const std::string& name = "") const;

		// Getters:
		const emberCommon::DeferredGeometryRenderState& GetRenderState() const;
		int32_t GetRenderQueue() const;

		// Setters:
		void SetCullMode(emberCommon::CullMode cullMode);
		void SetRenderQueue(int32_t renderQueue);
		void SetShadowMaterial(ShadowMaterial shadowMaterial);	// keeps the current shadow material if the handle is empty or expired.
		void ResetShadowMaterial();

	private: // Methods:
		// Constructors:
		DeferredMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable);
		DeferredMaterialResource(const DeferredMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name);
	};
}