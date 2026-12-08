#include "callProperties.h"
#include "buffer.h"
#include "commonMaterialPass.h"
#include "gpuResourceFactory.h"
#include "iDescriptorSetBinding.h"
#include "logger.h"
#include "material.h"
#include "shadowMaterial.h"
#include "texture.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{

	// Public methods:
	// Constructor/Destructor:
	CallProperties::CallProperties()
	{
		m_ownsICallDescriptorSetBinding = false;
		m_callDescriptorSetBindingExpired = false;
		m_callDescriptorSetBindingGeneration = 0;
		m_pICallDescriptorSetBinding = nullptr;
	}
	CallProperties::CallProperties(const Material& material)
	{
		emberBackendInterface::IMaterial* pIMaterial = material.TryGetInterfaceHandle();
		m_ownsICallDescriptorSetBinding = true;
		m_callDescriptorSetBindingExpired = false;
		m_pICallDescriptorSetBinding = GpuResourceFactory::CreateDrawCallDescriptorSetBinding(pIMaterial);
		m_callDescriptorSetBindingGeneration = m_pICallDescriptorSetBinding ? m_pICallDescriptorSetBinding->GetGeneration() : 0;

		// Link shadow callProperties:
		emberCommon::MaterialPass materialPass = material.GetMaterialPass();
		if (emberCommon::IsSurfaceMaterialPass(materialPass))
		{
			ShadowMaterial shadowMaterial = material.GetShadowMaterial();
			if (shadowMaterial.IsValid())
				m_pShadowProperties = std::make_unique<CallProperties>(shadowMaterial);
		}
	}
	CallProperties::~CallProperties()
	{
		if (m_ownsICallDescriptorSetBinding && m_pICallDescriptorSetBinding)
			delete m_pICallDescriptorSetBinding;
	}



	// Movable:
	CallProperties::CallProperties(CallProperties&& other) noexcept
	{
		m_ownsICallDescriptorSetBinding = other.m_ownsICallDescriptorSetBinding;
		m_callDescriptorSetBindingExpired = other.m_callDescriptorSetBindingExpired;
		m_callDescriptorSetBindingGeneration = other.m_callDescriptorSetBindingGeneration;
		m_pICallDescriptorSetBinding = other.m_pICallDescriptorSetBinding;
		m_pShadowProperties = std::move(other.m_pShadowProperties);

		other.m_ownsICallDescriptorSetBinding = false;
		other.m_callDescriptorSetBindingExpired = false;
		other.m_callDescriptorSetBindingGeneration = 0;
		other.m_pICallDescriptorSetBinding = nullptr;
	}
	CallProperties& CallProperties::operator=(CallProperties&& other) noexcept
	{
		if (this != &other)
		{
			if (m_ownsICallDescriptorSetBinding)
				delete m_pICallDescriptorSetBinding;

			m_ownsICallDescriptorSetBinding = other.m_ownsICallDescriptorSetBinding;
			m_callDescriptorSetBindingExpired = other.m_callDescriptorSetBindingExpired;
			m_callDescriptorSetBindingGeneration = other.m_callDescriptorSetBindingGeneration;
			m_pICallDescriptorSetBinding = other.m_pICallDescriptorSetBinding;
			m_pShadowProperties = std::move(other.m_pShadowProperties);

			other.m_ownsICallDescriptorSetBinding = false;
			other.m_callDescriptorSetBindingExpired = false;
			other.m_callDescriptorSetBindingGeneration = 0;
			other.m_pICallDescriptorSetBinding = nullptr;
		}
		return *this;
	}



	// Copy:
	CallProperties CallProperties::Copy() const
	{
		ValidateCallDescriptorSetBinding();
		CallProperties copy;
		if (m_pICallDescriptorSetBinding != nullptr)
		{
			copy.m_pICallDescriptorSetBinding = m_pICallDescriptorSetBinding->GetCopy().release();
			copy.m_ownsICallDescriptorSetBinding = true;
			copy.m_callDescriptorSetBindingGeneration = copy.m_pICallDescriptorSetBinding->GetGeneration();
		}
		if (m_pShadowProperties != nullptr)
			copy.m_pShadowProperties = std::make_unique<CallProperties>(m_pShadowProperties->Copy());
		return copy;
	}



	// Setters:
	void CallProperties::SetTexture(const std::string& name, const Texture& texture)
	{
		GetValidCallInterfaceHandle()->SetTexture(name, texture.GetInterfaceHandle());
	}
	void CallProperties::SetBuffer(const std::string& name, Buffer& buffer)
	{
		GetValidCallInterfaceHandle()->SetBuffer(name, buffer.GetInterfaceHandle());
	}



	// Uniform Buffer Setters:
	// Simple members:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, int value)
	{
		GetValidCallInterfaceHandle()->SetInt(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, bool value)
	{
		GetValidCallInterfaceHandle()->SetBool(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, float value)
	{
		GetValidCallInterfaceHandle()->SetFloat(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float2& value)
	{
		GetValidCallInterfaceHandle()->SetFloat2(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float3& value)
	{
		GetValidCallInterfaceHandle()->SetFloat3(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float4x4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4x4(bufferName, memberName, value);
	}
	// Array members:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, int value)
	{
		GetValidCallInterfaceHandle()->SetInt(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, bool value)
	{
		GetValidCallInterfaceHandle()->SetBool(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, float value)
	{
		GetValidCallInterfaceHandle()->SetFloat(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float2& value)
	{
		GetValidCallInterfaceHandle()->SetFloat2(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float3& value)
	{
		GetValidCallInterfaceHandle()->SetFloat3(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4x4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4x4(bufferName, arrayName, arrayIndex, value);
	}
	// Struct members inside arrays:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, int value)
	{
		GetValidCallInterfaceHandle()->SetInt(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, bool value)
	{
		GetValidCallInterfaceHandle()->SetBool(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, float value)
	{
		GetValidCallInterfaceHandle()->SetFloat(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float2& value)
	{
		GetValidCallInterfaceHandle()->SetFloat2(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float3& value)
	{
		GetValidCallInterfaceHandle()->SetFloat3(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4x4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4x4(bufferName, arrayName, arrayIndex, memberName, value);
	}
	// Arrays inside arrays:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, int value)
	{
		GetValidCallInterfaceHandle()->SetInt(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, bool value)
	{
		GetValidCallInterfaceHandle()->SetBool(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, float value)
	{
		GetValidCallInterfaceHandle()->SetFloat(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float2& value)
	{
		GetValidCallInterfaceHandle()->SetFloat2(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float3& value)
	{
		GetValidCallInterfaceHandle()->SetFloat3(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4x4& value)
	{
		GetValidCallInterfaceHandle()->SetFloat4x4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}



	// Getters:
	bool CallProperties::HasBinding(const std::string& name)
	{
		ValidateCallDescriptorSetBinding();
		if (m_pICallDescriptorSetBinding && m_pICallDescriptorSetBinding->HasBinding(name))
			return true;
		return false;
	}
	bool CallProperties::HasShadowProperties()
	{
		return m_pShadowProperties != nullptr && m_pShadowProperties->GetCallInterfaceHandle() != nullptr;
	}
	CallProperties& CallProperties::GetShadowProperties()
	{
		if (!HasShadowProperties())
			throw std::runtime_error("CallProperties::GetShadowProperties() failed. Shadow properties are not available.");
		return *m_pShadowProperties;
	}



	// Uniform Buffer Getters:
	// Simple members:
	int CallProperties::GetInt(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetInt(bufferName, memberName);
	}
	bool CallProperties::GetBool(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetBool(bufferName, memberName);
	}
	float CallProperties::GetFloat(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat(bufferName, memberName);
	}
	Float2 CallProperties::GetFloat2(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat2(bufferName, memberName);
	}
	Float3 CallProperties::GetFloat3(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat3(bufferName, memberName);
	}
	Float4 CallProperties::GetFloat4(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4(bufferName, memberName);
	}
	Float4x4 CallProperties::GetFloat4x4(const std::string& bufferName, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4x4(bufferName, memberName);
	}
	// Array members:
	int CallProperties::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetInt(bufferName, arrayName, arrayIndex);
	}
	bool CallProperties::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetBool(bufferName, arrayName, arrayIndex);
	}
	float CallProperties::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat(bufferName, arrayName, arrayIndex);
	}
	Float2 CallProperties::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat2(bufferName, arrayName, arrayIndex);
	}
	Float3 CallProperties::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat3(bufferName, arrayName, arrayIndex);
	}
	Float4 CallProperties::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4(bufferName, arrayName, arrayIndex);
	}
	Float4x4 CallProperties::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4x4(bufferName, arrayName, arrayIndex);
	}
	// Array of structs members:
	int CallProperties::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetInt(bufferName, arrayName, arrayIndex, memberName);
	}
	bool CallProperties::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetBool(bufferName, arrayName, arrayIndex, memberName);
	}
	float CallProperties::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat(bufferName, arrayName, arrayIndex, memberName);
	}
	Float2 CallProperties::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat2(bufferName, arrayName, arrayIndex, memberName);
	}
	Float3 CallProperties::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat3(bufferName, arrayName, arrayIndex, memberName);
	}
	Float4 CallProperties::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4(bufferName, arrayName, arrayIndex, memberName);
	}
	Float4x4 CallProperties::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4x4(bufferName, arrayName, arrayIndex, memberName);
	}
	// Array of arrays members:
	int CallProperties::GetInt(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetInt(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	bool CallProperties::GetBool(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetBool(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	float CallProperties::GetFloat(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float2 CallProperties::GetFloat2(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat2(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float3 CallProperties::GetFloat3(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat3(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float4 CallProperties::GetFloat4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}
	Float4x4 CallProperties::GetFloat4x4(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex) const
	{
		return GetValidCallInterfaceHandle()->GetFloat4x4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex);
	}



	// Debugging:
	void CallProperties::Print() const
	{
		if (m_pICallDescriptorSetBinding)
			m_pICallDescriptorSetBinding->Print();
	}
	void CallProperties::PrintMaps() const
	{
		if (m_pICallDescriptorSetBinding)
			m_pICallDescriptorSetBinding->PrintMaps();
	}



	// Private methods:
	CallProperties::CallProperties(emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding)
	{
		m_ownsICallDescriptorSetBinding = false;
		m_callDescriptorSetBindingExpired = false;
		m_pICallDescriptorSetBinding = pICallDescriptorSetBinding;
		m_callDescriptorSetBindingGeneration = m_pICallDescriptorSetBinding ? m_pICallDescriptorSetBinding->GetGeneration() : 0;
	}
	void CallProperties::ValidateCallDescriptorSetBinding() const
	{
		if (!m_pICallDescriptorSetBinding)
			return;
		if (m_pICallDescriptorSetBinding->GetGeneration() == m_callDescriptorSetBindingGeneration)
			return;

		LOG_WARN("CallProperties points to an expired call descriptor set binding. Ignoring stale call-local properties until this CallProperties is reassigned.");
		m_pICallDescriptorSetBinding = nullptr;
		m_ownsICallDescriptorSetBinding = false;
		m_callDescriptorSetBindingExpired = true;
		m_callDescriptorSetBindingGeneration = 0;
	}
	void CallProperties::SetShadowProperties(CallProperties&& shadowProperties)
	{
		if (shadowProperties.GetCallInterfaceHandle() == nullptr)
		{
			m_pShadowProperties.reset();
			return;
		}
		m_pShadowProperties = std::make_unique<CallProperties>(std::move(shadowProperties));
	}
	emberBackendInterface::IDescriptorSetBinding* CallProperties::GetCallInterfaceHandle()
	{
		ValidateCallDescriptorSetBinding();
		return m_pICallDescriptorSetBinding;
	}
	emberBackendInterface::IDescriptorSetBinding* CallProperties::GetValidCallInterfaceHandle() const
	{
		ValidateCallDescriptorSetBinding();
		if (m_pICallDescriptorSetBinding)
			return m_pICallDescriptorSetBinding;
		if (m_callDescriptorSetBindingExpired)
			throw std::runtime_error("CallProperties: call descriptor set binding has expired.");
		throw std::runtime_error("CallProperties: call descriptor set binding not available.");
	}



	// Setters:
	void CallProperties::SetBuffer(const std::string& name, emberBackendInterface::IBuffer& buffer)
	{
		GetValidCallInterfaceHandle()->SetBuffer(name, &buffer);
	}
}