#include "instanceBuffer.h"
#include "gpuResourceFactory.h"
#include "iBuffer.h"
#include "iInstanceBuffer.h"



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	InstanceBuffer::InstanceBuffer()
	{
		
	}
	InstanceBuffer::InstanceBuffer(uint32_t count, const std::string& name)
		: Buffer(GpuResourceFactory::CreateInstanceBuffer(count), name)
	{

	}
	InstanceBuffer::~InstanceBuffer()
	{
		
	}



	// Movable:
	InstanceBuffer::InstanceBuffer(InstanceBuffer&& other) noexcept = default;
	InstanceBuffer& InstanceBuffer::operator=(InstanceBuffer&& other) noexcept = default;



	// Copy:
	InstanceBuffer InstanceBuffer::Copy() const
	{
		if (!IsValid())
			return {};

		InstanceBuffer copy(GetCount(), GetName());
		const emberBackendInterface::IInstanceBuffer& source = dynamic_cast<const emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer);
		source.Copy(dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*copy.m_pIBuffer));
		return copy;
	}



	// History:
	bool InstanceBuffer::HasHistory() const
	{
		if (!IsValid())
			return false;
		return dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).HasHistory();
	}
	void InstanceBuffer::ResetHistory()
	{
		if (!IsValid())
			return;
		dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).ResetHistory();
	}
}