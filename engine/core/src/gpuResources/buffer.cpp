#include "buffer.h"
#include "gpuResourceFactory.h"
#include "iBuffer.h"
#include <stdexcept>
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	BufferResource::BufferResource() = default;
	BufferResource::BufferResource(uint32_t count, uint32_t elementSize, const std::string& name, emberCommon::BufferUsage usage)
		: BufferResource(GpuResourceFactory::CreateBuffer(count, elementSize, usage), name, usage)
	{

	}
	BufferResource::~BufferResource()
	{
		// Queued draw and compute calls may still reference the backend buffer:
		if (m_pIBuffer)
			GpuResourceFactory::RetireBuffer(m_pIBuffer.release());
	}



	// Movable:
	BufferResource::BufferResource(BufferResource&& other) noexcept
		: m_name(other.m_name), m_usage(other.m_usage), m_pIBuffer(std::move(other.m_pIBuffer))
	{
		m_lifetime.TransferFrom(other.m_lifetime, *this);
	}
	BufferResource& BufferResource::operator=(BufferResource&& other) noexcept
	{
		if (this == &other)
			return *this;

		if (m_pIBuffer)
			GpuResourceFactory::RetireBuffer(m_pIBuffer.release());
		m_name = other.m_name;
		m_usage = other.m_usage;
		m_pIBuffer = std::move(other.m_pIBuffer);
		m_lifetime.TransferFrom(other.m_lifetime, *this);
		return *this;
	}



	// Copy:
	BufferResource BufferResource::Copy() const
	{
		if (IsEmpty())
			return {};

		BufferResource copy(GetCount(), GetElementSize(), GetName(), m_usage);
		CopyContentTo(copy);
		return copy;
	}



	// Getters:
	Buffer BufferResource::GetHandle() &
	{
		return m_lifetime.GetHandle(*this);
	}
	std::string BufferResource::GetName() const
	{
		return m_name;
	}
	uint64_t BufferResource::GetSize() const
	{
		return m_pIBuffer != nullptr ? m_pIBuffer->GetSize() : 0;
	}
	uint32_t BufferResource::GetCount() const
	{
		return m_pIBuffer != nullptr ? m_pIBuffer->GetCount() : 0;
	}
	uint32_t BufferResource::GetElementSize() const
	{
		return m_pIBuffer != nullptr ? m_pIBuffer->GetElementSize() : 0;
	}
	emberCommon::BufferUsage BufferResource::GetUsage() const
	{
		return m_usage;
	}
	bool BufferResource::IsEmpty() const
	{
		return GetCount() == 0;
	}



	// Upload/Download:
	void BufferResource::Upload(const void* pSrc, uint64_t size)
	{
		GetInterfaceHandle()->Upload(pSrc, size);
	}
	void BufferResource::Download(void* pDst, uint64_t size)
	{
		GetInterfaceHandle()->Download(pDst, size);
	}



	// Protected Methods:
	// Constructor:
	BufferResource::BufferResource(emberBackendInterface::IBuffer* pIBuffer, const std::string& name, emberCommon::BufferUsage usage)
		: m_name(name), m_usage(usage), m_pIBuffer(pIBuffer)
	{
		if (!m_pIBuffer)
			throw std::runtime_error("BufferResource constructor failed. Backend buffer is nullptr.");
		if (!m_name.empty())
			m_pIBuffer->SetDebugName(m_name);
	}



	// Copy:
	void BufferResource::CopyContentTo(BufferResource& destination) const
	{
		GetInterfaceHandle()->CopyTo(*destination.GetInterfaceHandle());
	}



	// Private Methods:
	// Backend access:
	emberBackendInterface::IBuffer* BufferResource::GetInterfaceHandle() const
	{
		if (m_pIBuffer == nullptr)
			throw std::runtime_error("BufferResource::GetInterfaceHandle() failed. Buffer has no backend buffer.");
		return m_pIBuffer.get();
	}
}