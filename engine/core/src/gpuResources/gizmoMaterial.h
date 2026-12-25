#pragma once
#include "material.h"
#include "commonCullMode.h"
#include "commonGizmoRenderMode.h"
#include "commonGizmoRenderState.h"
#include "emberCoreExport.h"
#include <cstdint>
#include <memory>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class GizmoMaterialResource;
	using GizmoMaterial = ResourceHandle<GizmoMaterialResource>;



	// Material for gizmos.
	class EMBER_CORE_API GizmoMaterialResource : public MaterialResource
	{
		// Friends:
		friend class MaterialManager;

	public: // Methods:
		// Constructor/Destructor:
		GizmoMaterialResource();
		~GizmoMaterialResource() override;

		// Non-copyable:
		GizmoMaterialResource(const GizmoMaterialResource&) = delete;
		GizmoMaterialResource& operator=(const GizmoMaterialResource&) = delete;

		// Movable:
		GizmoMaterialResource(GizmoMaterialResource&& other) noexcept;
		GizmoMaterialResource& operator=(GizmoMaterialResource&& other) noexcept;

		// Copy:
		GizmoMaterialResource Copy(const std::string& name = "") const;	// an empty name keeps the name of the source.
		GizmoMaterialResource CopyWithDefaultBindings(const std::string& name = "") const;

		// Getters:
		emberCommon::GizmoRenderMode GetRenderMode() const;
		const emberCommon::GizmoRenderState& GetRenderState() const;
		int32_t GetRenderQueue() const;
		bool GetIsTransparent() const;

		// Setters:
		void SetRenderMode(emberCommon::GizmoRenderMode renderMode);
		void SetCullMode(emberCommon::CullMode cullMode);
		void SetRenderQueue(int32_t renderQueue);

	private: // Methods:
		// Constructors:
		GizmoMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable);
		GizmoMaterialResource(const GizmoMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name);
	};
}