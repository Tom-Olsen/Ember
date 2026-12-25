#include "forwardMaterial.h"
#include "iMaterial.h"
#include "logger.h"
#include "shadowMaterial.h"
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	ForwardMaterialResource::ForwardMaterialResource() = default;
	ForwardMaterialResource::~ForwardMaterialResource() = default;



	// Movable:
	ForwardMaterialResource::ForwardMaterialResource(ForwardMaterialResource&& other) noexcept = default;
	ForwardMaterialResource& ForwardMaterialResource::operator=(ForwardMaterialResource&& other) noexcept = default;



	// Copy:
	ForwardMaterialResource ForwardMaterialResource::Copy(const std::string& name) const
	{
		return ForwardMaterialResource(*this, emberCommon::MaterialBindingCloneMode::copyBindings, name);
	}
	ForwardMaterialResource ForwardMaterialResource::CopyWithDefaultBindings(const std::string& name) const
	{
		return ForwardMaterialResource(*this, emberCommon::MaterialBindingCloneMode::defaultBindings, name);
	}



	// Getters:
	emberCommon::ForwardRenderMode ForwardMaterialResource::GetRenderMode() const
	{
		return GetInterfaceHandle()->GetForwardRenderMode();
	}
	const emberCommon::ForwardRenderState& ForwardMaterialResource::GetRenderState() const
	{
		return GetInterfaceHandle()->GetForwardRenderState();
	}
	int32_t ForwardMaterialResource::GetRenderQueue() const
	{
		return GetInterfaceHandle()->GetRenderQueue();
	}
	bool ForwardMaterialResource::GetIsTransparent() const
	{
		return GetInterfaceHandle()->IsTransparent();
	}



	// Setters:
	void ForwardMaterialResource::SetRenderMode(emberCommon::ForwardRenderMode renderMode)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetForwardRenderMode(renderMode);
		else
			LOG_WARN("ForwardMaterialResource::SetRenderMode(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void ForwardMaterialResource::SetCullMode(emberCommon::CullMode cullMode)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetCullMode(cullMode);
		else
			LOG_WARN("ForwardMaterialResource::SetCullMode(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void ForwardMaterialResource::SetRenderQueue(int32_t renderQueue)
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			pIMaterial->SetRenderQueue(renderQueue);
		else
			LOG_WARN("ForwardMaterialResource::SetRenderQueue(...) failed. Material '{}' is uninitialized or immutable.", GetName());
	}
	void ForwardMaterialResource::SetShadowMaterial(ShadowMaterial shadowMaterial)
	{
		if (TryGetMutableInterfaceHandle() == nullptr)
		{
			LOG_WARN("ForwardMaterialResource::SetShadowMaterial(...) failed. Material '{}' is uninitialized or immutable.", GetName());
			return;
		}
		if (!shadowMaterial.IsValid())
		{
			LOG_WARN("ForwardMaterialResource::SetShadowMaterial(...) failed. Shadow material is empty or expired: material='{}'.", GetName());
			return;
		}
		m_shadowMaterial = shadowMaterial;
	}
	void ForwardMaterialResource::ResetShadowMaterial()
	{
		if (TryGetMutableInterfaceHandle() == nullptr)
		{
			LOG_WARN("ForwardMaterialResource::ResetShadowMaterial() failed. Material '{}' is uninitialized or immutable.", GetName());
			return;
		}
		m_shadowMaterial = ShadowMaterial();
	}



	// Private Methods:
	// Constructors:
	ForwardMaterialResource::ForwardMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable)
		: MaterialResource(name, std::move(pIMaterial), isMutable)
	{

	}
	ForwardMaterialResource::ForwardMaterialResource(const ForwardMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name)
		: MaterialResource(source, bindingCloneMode, name)
	{

	}
}