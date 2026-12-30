#include "material.h"
#include "assetManager.h"
#include "gpuResourceFactory.h"
#include "iMaterial.h"
#include "resourceMap.h"
#include "shadowMaterial.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Destructor:
	MaterialResource::~MaterialResource()
	{
		// Queued draw calls may still reference the backend material:
		if (m_pIMaterial)
			GpuResourceFactory::RetireMaterial(m_pIMaterial.release());
	}



	// Getters:
	Material MaterialResource::GetHandle() &
	{
		return m_lifetime.GetHandle(*this);
	}
	const emberCommon::AssetId& MaterialResource::GetAssetId() const
	{
		return m_assetId;
	}
	const std::string& MaterialResource::GetName() const
	{
		return m_name;
	}
	emberCommon::MaterialPass MaterialResource::GetMaterialPass() const
	{
		return GetInterfaceHandle()->GetMaterialPass();
	}
	emberCommon::CullMode MaterialResource::GetCullMode() const
	{
		return GetInterfaceHandle()->GetCullMode();
	}
	ShadowMaterial MaterialResource::GetShadowMaterial() const
	{
		if (!emberCommon::IsSurfaceMaterialPass(GetMaterialPass()))
			return ShadowMaterial();
		return m_shadowMaterial.IsValidAndNotEmpty() ? m_shadowMaterial : AssetManager::GetDefaultShadowMaterial();
	}
	bool MaterialResource::IsEmpty() const
	{
		return m_pIMaterial == nullptr;
	}



	// Debugging:
	void MaterialResource::Print() const
	{
		GetInterfaceHandle()->Print();
	}



	// Protected Methods:
	// Constructors:
	MaterialResource::MaterialResource() = default;
	MaterialResource::MaterialResource(const std::string& name, std::unique_ptr<emberBackendInterface::IMaterial> pIMaterial, bool isMutable)
		: m_name(name), m_pIMaterial(std::move(pIMaterial)), m_isMutable(isMutable)
	{

	}
	MaterialResource::MaterialResource(const MaterialResource& source, emberCommon::MaterialBindingCloneMode bindingCloneMode, const std::string& name)
		: m_name(name.empty() ? source.m_name : name), m_shadowMaterial(source.m_shadowMaterial)
	{
		// The copy of an empty material is empty:
		if (source.IsEmpty())
			return;
		emberCommon::MaterialCloneInfo materialCloneInfo{ bindingCloneMode, m_name };
		m_pIMaterial.reset(GpuResourceFactory::CloneMaterial(source.GetInterfaceHandle(), materialCloneInfo));
	}



	// Movable: (protected to prevent slicing)
	MaterialResource::MaterialResource(MaterialResource&& other) noexcept
		: Shader(std::move(other))
		, m_name(other.m_name)
		, m_pIMaterial(std::move(other.m_pIMaterial))
		, m_shadowMaterial(other.m_shadowMaterial)
		, m_isMutable(other.m_isMutable)
	{
		m_lifetime.TransferFrom(other.m_lifetime, *this);
	}
	MaterialResource& MaterialResource::operator=(MaterialResource&& other) noexcept
	{
		if (this == &other)
			return *this;

		// Queued draw calls may still reference the replaced backend material:
		if (m_pIMaterial)
			GpuResourceFactory::RetireMaterial(m_pIMaterial.release());

		Shader::operator=(std::move(other));
		if (m_pAssetLibrary == nullptr)	// assets keep the name their library knows
			m_name = other.m_name;
		m_pIMaterial = std::move(other.m_pIMaterial);
		m_shadowMaterial = other.m_shadowMaterial;
		m_isMutable = other.m_isMutable;
		m_lifetime.TransferFrom(other.m_lifetime, *this);
		return *this;
	}



	// Backend access:
	emberBackendInterface::IMaterial* MaterialResource::TryGetInterfaceHandle() const
	{
		return m_pIMaterial.get();
	}
	emberBackendInterface::IMaterial* MaterialResource::TryGetMutableInterfaceHandle() const
	{
		return m_isMutable ? m_pIMaterial.get() : nullptr;
	}
	emberBackendInterface::IMaterial* MaterialResource::GetInterfaceHandle() const
	{
		if (IsEmpty())
			throw std::runtime_error("MaterialResource::GetInterfaceHandle() failed. Material has no backend material.");
		return m_pIMaterial.get();
	}
	emberBackendInterface::IDescriptorSetBinding* MaterialResource::TryGetShaderDescriptorSetBinding() const
	{
		if (emberBackendInterface::IMaterial* pIMaterial = TryGetMutableInterfaceHandle())
			return pIMaterial->GetShaderDescriptorSetBinding();
		return nullptr;
	}



	// Private Methods:
	// Copy:
	void MaterialResource::RemapReferences(const ResourceMap& resourceMap)
	{
		// redirects the shadow material handle and the bindings of a copied MaterialResource.
		m_shadowMaterial = resourceMap.Remap(m_shadowMaterial);
		if (m_pIMaterial)
			resourceMap.RemapBindings(*m_pIMaterial->GetShaderDescriptorSetBinding());
	}
}