#include "deferredMaterial.h"
#include "iMaterial.h"
#include "logger.h"
#include "shadowMaterial.h"
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	DeferredMaterialResource::DeferredMaterialResource() = default;
	DeferredMaterialResource::~DeferredMaterialResource() = default;



	// Movable:
	DeferredMaterialResource::DeferredMaterialResource(DeferredMaterialResource&& other) noexcept = default;
	DeferredMaterialResource& DeferredMaterialResource::operator=(DeferredMaterialResource&& other) noexcept = default;



	// Copy:
	DeferredMaterialResource DeferredMaterialResource::Copy(const std::string& name) const
	{
		return DeferredMaterialResource(*this, emberCommon::MaterialBindingCloneMode::copyBindings, name);
	}
	DeferredMaterialResource DeferredMaterialResource::CopyWithDefaultBindings(const std::string& name) const
	{
		return DeferredMaterialResource(*this, emberCommon::MaterialBindingCloneMode::defaultBindings, name);
	}



	// Getters:
	const emberCommon::DeferredGeometryRenderState& DeferredMaterialResource::GetRenderState() const
	{
		return GetInterfaceHandle()->GetDeferredGeometryRenderState();
	}
	int32_t DeferredMaterialResource::GetRenderQueue() const
	{
		return GetInterfaceHandle()->GetRenderQueue();
	}



	// Setters:
	void DeferredMaterialResource::SetCullMode(emberCommon::CullMode cullMode)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetCullMode(cullMode);
		else
			LOG_WARN("DeferredMaterialResource::SetCullMode(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void DeferredMaterialResource::SetRenderQueue(int32_t renderQueue)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetRenderQueue(renderQueue);
		else
			LOG_WARN("DeferredMaterialResource::SetRenderQueue(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void DeferredMaterialResource::SetShadowMaterial(ShadowMaterial shadowMaterial)
	{
		if (TryGetMutableInterfaceHandle() == nullptr)
		{
			LOG_WARN("DeferredMaterialResource::SetShadowMaterial(...) failed. Material '{}' is uninitialized or immutable.", GetName());
			return;
		}
		if (!shadowMaterial.IsValid())
		{
			LOG_WARN("DeferredMaterialResource::SetShadowMaterial(...) failed. Shadow material is empty or expired: material='{}'.", GetName());
			return;
		}
		m_shadowMaterial = shadowMaterial;
	}
	void DeferredMaterialResource::ResetShadowMaterial()
	{
		if (TryGetMutableInterfaceHandle() == nullptr)
		{
			LOG_WARN("DeferredMaterialResource::ResetShadowMaterial() failed. Material '{}' is uninitialized or immutable.", GetName());
			return;
		}
		m_shadowMaterial = ShadowMaterial();
	}



	// Private Methods:
	// Constructors:
	DeferredMaterialResource::DeferredMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable)
		: MaterialResource(name, std::move(pIMaterial), isMutable)
	{

	}
	DeferredMaterialResource::DeferredMaterialResource(const DeferredMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name)
		: MaterialResource(source, bindingCloneMode, name)
	{

	}
}