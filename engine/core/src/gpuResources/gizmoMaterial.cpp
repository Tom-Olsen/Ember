#include "gizmoMaterial.h"
#include "iMaterial.h"
#include "logger.h"
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	GizmoMaterialResource::GizmoMaterialResource() = default;
	GizmoMaterialResource::~GizmoMaterialResource() = default;



	// Movable:
	GizmoMaterialResource::GizmoMaterialResource(GizmoMaterialResource&& other) noexcept = default;
	GizmoMaterialResource& GizmoMaterialResource::operator=(GizmoMaterialResource&& other) noexcept = default;



	// Copy:
	GizmoMaterialResource GizmoMaterialResource::Copy(const std::string& name) const
	{
		return GizmoMaterialResource(*this, emberCommon::MaterialBindingCloneMode::copyBindings, name);
	}
	GizmoMaterialResource GizmoMaterialResource::CopyWithDefaultBindings(const std::string& name) const
	{
		return GizmoMaterialResource(*this, emberCommon::MaterialBindingCloneMode::defaultBindings, name);
	}



	// Getters:
	emberCommon::GizmoRenderMode GizmoMaterialResource::GetRenderMode() const
	{
		return GetInterfaceHandle()->GetGizmoRenderMode();
	}
	const emberCommon::GizmoRenderState& GizmoMaterialResource::GetRenderState() const
	{
		return GetInterfaceHandle()->GetGizmoRenderState();
	}
	int32_t GizmoMaterialResource::GetRenderQueue() const
	{
		return GetInterfaceHandle()->GetRenderQueue();
	}
	bool GizmoMaterialResource::GetIsTransparent() const
	{
		return GetInterfaceHandle()->IsTransparent();
	}



	// Setters:
	void GizmoMaterialResource::SetRenderMode(emberCommon::GizmoRenderMode renderMode)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetGizmoRenderMode(renderMode);
		else
			LOG_WARN("GizmoMaterialResource::SetRenderMode(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void GizmoMaterialResource::SetCullMode(emberCommon::CullMode cullMode)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetCullMode(cullMode);
		else
			LOG_WARN("GizmoMaterialResource::SetCullMode(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void GizmoMaterialResource::SetRenderQueue(int32_t renderQueue)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetRenderQueue(renderQueue);
		else
			LOG_WARN("GizmoMaterialResource::SetRenderQueue(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}



	// Private Methods:
	// Constructors:
	GizmoMaterialResource::GizmoMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable)
		: MaterialResource(name, std::move(pIMaterial), isMutable)
	{

	}
	GizmoMaterialResource::GizmoMaterialResource(const GizmoMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name)
		: MaterialResource(source, bindingCloneMode, name)
	{

	}
}