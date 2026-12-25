#include "shadowMaterial.h"
#include "iMaterial.h"
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	ShadowMaterialResource::ShadowMaterialResource() = default;
	ShadowMaterialResource::~ShadowMaterialResource() = default;



	// Movable:
	ShadowMaterialResource::ShadowMaterialResource(ShadowMaterialResource&& other) noexcept = default;
	ShadowMaterialResource& ShadowMaterialResource::operator=(ShadowMaterialResource&& other) noexcept = default;



	// Copy:
	ShadowMaterialResource ShadowMaterialResource::Copy(const std::string& name) const
	{
		return ShadowMaterialResource(*this, emberCommon::MaterialBindingCloneMode::copyBindings, name);
	}



	// Private Methods:
	// Constructors:
	ShadowMaterialResource::ShadowMaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable)
		: MaterialResource(name, std::move(pIMaterial), isMutable)
	{

	}
	ShadowMaterialResource::ShadowMaterialResource(const ShadowMaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name)
		: MaterialResource(source, bindingCloneMode, name)
	{

	}
}