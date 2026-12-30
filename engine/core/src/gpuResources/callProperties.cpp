#include "callProperties.h"
#include "buffer.h"
#include "commonMaterialPass.h"
#include "gpuResourceFactory.h"
#include "iDescriptorSetBinding.h"
#include "iMaterial.h"
#include "logger.h"
#include "material.h"
#include "resourceMap.h"
#include "shadowMaterial.h"
#include "texture.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{
	using emberBackendInterface::IDescriptorSetBinding;

	// Public Methods:
	// Constructor/Destructor:
	CallProperties::CallProperties()
	{
		
	}
	CallProperties::CallProperties(Material material)
	{
		if (!material.IsValidAndNotEmpty())
		{
			LOG_WARN("CallProperties::CallProperties(...) failed. Material is empty or expired.");
			return;
		}

		m_pICallDescriptorSetBinding = GpuResourceFactory::CreateDrawCallDescriptorSetBinding(material->GetInterfaceHandle());
		if (m_pICallDescriptorSetBinding)
			m_bindingState = BindingState::owned;

		// Link shadow callProperties (shadowMaterial invalid for none surface materials):
		ShadowMaterial shadowMaterial = material->GetShadowMaterial();
		if (shadowMaterial.IsValid())
			m_pShadowProperties = std::make_unique<CallProperties>(shadowMaterial);
	}
	CallProperties::~CallProperties()
	{
		if (m_bindingState == BindingState::owned)
			delete m_pICallDescriptorSetBinding;
	}



	// Movable:
	CallProperties::CallProperties(CallProperties&& other) noexcept
	{
		*this = std::move(other);
	}
	CallProperties& CallProperties::operator=(CallProperties&& other) noexcept
	{
		if (this != &other)
		{
			if (m_bindingState == BindingState::owned)
				delete m_pICallDescriptorSetBinding;

			m_bindingState = other.m_bindingState;
			m_callDescriptorSetBindingGeneration = other.m_callDescriptorSetBindingGeneration;
			m_pICallDescriptorSetBinding = other.m_pICallDescriptorSetBinding;
			m_pShadowProperties = std::move(other.m_pShadowProperties);

			other.m_bindingState = BindingState::uninitialized;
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
			copy.m_bindingState = BindingState::owned;
		}
		else
			copy.m_bindingState = m_bindingState;
		if (m_pShadowProperties != nullptr)
			copy.m_pShadowProperties = std::make_unique<CallProperties>(m_pShadowProperties->Copy());
		return copy;
	}
	CallProperties CallProperties::Copy(const ResourceMap& resourceMap) const
	{
		CallProperties copy = Copy();
		copy.RemapBindings(resourceMap);
		return copy;
	}



	// Setters:
	void CallProperties::SetTexture(const std::string& name, Texture texture)
	{
		if (!texture.IsValidAndNotEmpty())
		{
			LOG_WARN("CallProperties::SetTexture(...) failed. Texture is empty or expired: name='{}'.", name);
			return;
		}
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetTexture(name, texture->GetInterfaceHandle());
	}
	void CallProperties::SetBuffer(const std::string& name, Buffer buffer)
	{
		if (!buffer.IsValidAndNotEmpty())
		{
			LOG_WARN("CallProperties::SetBuffer(...) failed. Buffer is empty or expired: name='{}'.", name);
			return;
		}
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBuffer(name, buffer->GetInterfaceHandle());
	}



	// Uniform Buffer Setters:
	// Simple members:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, int value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetInt(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, bool value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBool(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, float value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float2& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat2(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float3& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat3(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4(bufferName, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& memberName, const Float4x4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4x4(bufferName, memberName, value);
	}
	// Array members:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, int value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetInt(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, bool value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBool(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, float value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float2& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat2(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float3& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat3(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4(bufferName, arrayName, arrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const Float4x4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4x4(bufferName, arrayName, arrayIndex, value);
	}
	// Struct members inside arrays:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, int value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetInt(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, bool value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBool(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, float value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float2& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat2(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float3& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat3(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4(bufferName, arrayName, arrayIndex, memberName, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& memberName, const Float4x4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4x4(bufferName, arrayName, arrayIndex, memberName, value);
	}
	// Arrays inside arrays:
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, int value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetInt(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, bool value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBool(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, float value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float2& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat2(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float3& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat3(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}
	void CallProperties::SetValue(const std::string& bufferName, const std::string& arrayName, uint32_t arrayIndex, const std::string& subArrayName, uint32_t subArrayIndex, const Float4x4& value)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetFloat4x4(bufferName, arrayName, arrayIndex, subArrayName, subArrayIndex, value);
	}



	// Getters:
	bool CallProperties::IsCompatible(Material material) const
	{
		ValidateCallDescriptorSetBinding();
		return m_pICallDescriptorSetBinding != nullptr && material.IsValidAndNotEmpty()
			&& material->GetInterfaceHandle()->IsCompatible(m_pICallDescriptorSetBinding);
	}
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



	// Private Methods:
	// Skipped draws:
	CallProperties CallProperties::SkippedDraw()
	{
		CallProperties properties;
		properties.m_bindingState = BindingState::skippedDraw;
		return properties;
	}



	// Pooling constructor:
	// Wraps non-owned call descriptor set bindings supplied by Renderer/Compute call pools.
	CallProperties::CallProperties(emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding)
		: m_pICallDescriptorSetBinding(pICallDescriptorSetBinding)
	{
		if (m_pICallDescriptorSetBinding)
		{
			m_bindingState = BindingState::pooled;
			m_callDescriptorSetBindingGeneration = m_pICallDescriptorSetBinding->GetGeneration();
		}
	}



	// Binding access:
	void CallProperties::ValidateCallDescriptorSetBinding() const
	{
		if (m_bindingState != BindingState::pooled)
			return;
		if (m_pICallDescriptorSetBinding->GetGeneration() == m_callDescriptorSetBindingGeneration)
			return;

		LOG_WARN("CallProperties points to an expired call descriptor set binding.");
		m_pICallDescriptorSetBinding = nullptr;
		m_bindingState = BindingState::expired;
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
	void CallProperties::RemapBindings(const ResourceMap& resourceMap)
	{
		if (m_pICallDescriptorSetBinding != nullptr)
			resourceMap.RemapBindings(*m_pICallDescriptorSetBinding);
		if (m_pShadowProperties != nullptr)
			m_pShadowProperties->RemapBindings(resourceMap);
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
		if (m_bindingState == BindingState::expired)
			throw std::runtime_error("CallProperties: call descriptor set binding has expired.");
		throw std::runtime_error("CallProperties: call descriptor set binding not available.");
	}
	emberBackendInterface::IDescriptorSetBinding* CallProperties::GetWriteBinding() const
	{
		// Only a deliberately skipped draw can ignore writes.
		return m_bindingState == BindingState::skippedDraw ? nullptr : GetValidCallInterfaceHandle();
	}



	// Setters:
	void CallProperties::SetBuffer(const std::string& name, emberBackendInterface::IBuffer& buffer)
	{
		if (IDescriptorSetBinding* pBinding = GetWriteBinding())
			pBinding->SetBuffer(name, &buffer);
	}
}