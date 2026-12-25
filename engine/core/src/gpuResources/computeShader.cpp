#include "computeShader.h"
#include "gpuResourceFactory.h"
#include "iComputeShader.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	ComputeShaderResource::ComputeShaderResource() = default;
	ComputeShaderResource::~ComputeShaderResource()
	{
		// Queued dispatches may still reference the backend compute shader:
		if (m_pIComputeShader)
			GpuResourceFactory::RetireComputeShader(m_pIComputeShader.release());
	}



	// Movable:
	ComputeShaderResource::ComputeShaderResource(ComputeShaderResource&& other) noexcept
		: Shader(std::move(other))
		, m_name(other.m_name)	// copied, the library still needs the name of a moved-from asset
		, m_pIComputeShader(std::move(other.m_pIComputeShader))
		, m_isMutable(other.m_isMutable)
	{
		m_lifetime.TransferFrom(other.m_lifetime, *this);
	}
	ComputeShaderResource& ComputeShaderResource::operator=(ComputeShaderResource&& other) noexcept
	{
		if (this == &other)
			return *this;

		// Queued dispatches may still reference the replaced backend compute shader:
		if (m_pIComputeShader)
			GpuResourceFactory::RetireComputeShader(m_pIComputeShader.release());

		Shader::operator=(std::move(other));
		if (m_pAssetLibrary == nullptr)	// assets keep the name their library knows
			m_name = other.m_name;
		m_pIComputeShader = std::move(other.m_pIComputeShader);
		m_isMutable = other.m_isMutable;
		m_lifetime.TransferFrom(other.m_lifetime, *this);
		return *this;
	}



	// Getters:
	ComputeShader ComputeShaderResource::GetHandle() &
	{
		return m_lifetime.GetHandle(*this);
	}
	const emberCommon::AssetId& ComputeShaderResource::GetAssetId() const
	{
		return m_assetId;
	}
	const std::string& ComputeShaderResource::GetName() const
	{
		return m_name;
	}
	Uint3 ComputeShaderResource::GetBlockSize() const
	{
		return GetInterfaceHandle()->GetBlockSize();
	}
	bool ComputeShaderResource::IsValid() const
	{
		return m_pIComputeShader != nullptr;
	}



	// Debugging:
	void ComputeShaderResource::Print() const
	{
		GetInterfaceHandle()->Print();
	}



	// Private Methods:
	// Constructor:
	ComputeShaderResource::ComputeShaderResource(const std::string& name, std::unique_ptr<emberBackendInterface::IComputeShader> pIComputeShader, bool isMutable)
		: m_name(name), m_pIComputeShader(std::move(pIComputeShader)), m_isMutable(isMutable)
	{

	}



	// Backend access:
	emberBackendInterface::IComputeShader* ComputeShaderResource::TryGetInterfaceHandle() const
	{
		return m_pIComputeShader.get();
	}
	emberBackendInterface::IComputeShader* ComputeShaderResource::GetInterfaceHandle() const
	{
		if (!IsValid())
			throw std::runtime_error("ComputeShaderResource::GetInterfaceHandle() failed. Compute shader has no backend compute shader.");
		return m_pIComputeShader.get();
	}
	emberBackendInterface::IDescriptorSetBinding* ComputeShaderResource::TryGetShaderDescriptorSetBinding() const
	{
		return m_isMutable && m_pIComputeShader ? m_pIComputeShader->GetShaderDescriptorSetBinding() : nullptr;
	}
}