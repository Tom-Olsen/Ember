#include "buffer.h"
#include "gpuResourceFactory.h"
#include "iBuffer.h"
#include <stdexcept>



namespace emberCore
{
	// Private Methods:
	emberBackendInterface::IBuffer* Buffer::GetInterfaceHandle()
	{
		if (!IsValid())
			throw std::runtime_error("Buffer::GetInterfaceHandle() failed. Buffer is invalid.");
		return m_pIBuffer.get();
	}



	// Public Methods:
	// Constructor/Destructor:
	Buffer::Buffer()
	{
		m_pIBuffer = nullptr;
	}
	Buffer::Buffer(uint32_t count, uint32_t elementSize, const std::string& name, emberCommon::BufferUsage usage)
		: Buffer(GpuResourceFactory::CreateBuffer(count, elementSize, usage), name)
	{

	}
	Buffer::~Buffer()
	{

	}



	// Movable:
	Buffer::Buffer(Buffer&& other) noexcept = default;
	Buffer& Buffer::operator=(Buffer&& other) noexcept = default;



	// Getters:
	std::string Buffer::GetName() const
	{
		return m_name;
	}
	uint64_t Buffer::GetSize() const
	{
		return IsValid() ? m_pIBuffer->GetSize() : 0;
	}
	uint32_t Buffer::GetCount() const
	{
		return IsValid() ? m_pIBuffer->GetCount() : 0;
	}
	uint32_t Buffer::GetElementSize() const
	{
		return IsValid() ? m_pIBuffer->GetElementSize() : 0;
	}
	bool Buffer::IsValid() const
	{
		return m_pIBuffer != nullptr;
	}



	// Upload/Download:
	void Buffer::Upload(const void* pSrc, uint64_t size)
	{
		GetInterfaceHandle()->Upload(pSrc, size);
	}
	void Buffer::Download(void* pDst, uint64_t size)
	{
		GetInterfaceHandle()->Download(pDst, size);
	}



	// Protected Methods:
	// Constructor/Destructor:
	Buffer::Buffer(emberBackendInterface::IBuffer* pIBuffer, const std::string& name)
		: m_name(name), m_pIBuffer(pIBuffer)
	{
		if (!m_pIBuffer)
			throw std::runtime_error("Buffer constructor failed. Backend buffer is nullptr.");
		if (!m_name.empty())
			m_pIBuffer->SetDebugName(m_name);
	}
}