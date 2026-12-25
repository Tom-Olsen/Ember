#pragma once
#include "material.h"
#include "commonCullMode.h"
#include "commonForwardRenderMode.h"
#include "commonForwardRenderState.h"
#include "emberCoreExport.h"
#include <cstdint>
#include <memory>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class ForwardMaterialResource;
	using ForwardMaterial = ResourceHandle<ForwardMaterialResource>;



	// Material for surfaces drawn in the forward pass.
	class EMBER_CORE_API ForwardMaterialResource : public MaterialResource
	{
		// Friends:
		friend class MaterialManager;

	public: // Methods:
		// Constructor/Destructor:
		ForwardMaterialResource();
		~ForwardMaterialResource() override;

		// Non-copyable:
		ForwardMaterialResource(const ForwardMaterialResource&) = delete;
		ForwardMaterialResource& operator=(const ForwardMaterialResource&) = delete;

		// Movable:
		ForwardMaterialResource(ForwardMaterialResource&& other) noexcept;
		ForwardMaterialResource& operator=(ForwardMaterialResource&& other) noexcept;

		// Copy:
		ForwardMaterialResource Copy(const std::string& name = "") const;	// an empty name keeps the name of the source.
		ForwardMaterialResource CopyWithDefaultBindings(const std::string& name = "") const;

		// Getters:
		emberCommon::ForwardRenderMode GetRenderMode() const;
		const emberCommon::ForwardRenderState& GetRenderState() const;
		int32_t GetRenderQueue() const;
		bool GetIsTransparent() const;

		// Setters:
		void SetRenderMode(emberCommon::ForwardRenderMode renderMode);
		void SetCullMode(emberCommon::CullMode cullMode);
		void SetRenderQueue(int32_t renderQueue);
		void SetShadowMaterial(ShadowMaterial shadowMaterial);	// keeps the current shadow material if the handle is empty or expired.
		void ResetShadowMaterial();

	private: // Methods:
		// Constructors:
		ForwardMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable);
		ForwardMaterialResource(const ForwardMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name);
	};
}