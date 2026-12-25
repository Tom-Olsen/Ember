#include "instanceBuffer.h"
#include "gpuResourceFactory.h"
#include "iBuffer.h"
#include "iInstanceBuffer.h"



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	InstanceBufferResource::InstanceBufferResource()
	{
		
	}
	InstanceBufferResource::InstanceBufferResource(uint32_t count, const std::string& name)
		: BufferResource(GpuResourceFactory::CreateInstanceBuffer(count), name)
	{

	}
	InstanceBufferResource::~InstanceBufferResource()
	{
		
	}



	// Movable:
	InstanceBufferResource::InstanceBufferResource(InstanceBufferResource&& other) noexcept = default;
	InstanceBufferResource& InstanceBufferResource::operator=(InstanceBufferResource&& other) noexcept = default;



	// Copy:
	InstanceBufferResource InstanceBufferResource::Copy() const
	{
		if (!IsValid())
			return {};

		InstanceBufferResource copy(GetCount(), GetName());
		const emberBackendInterface::IInstanceBuffer& source = dynamic_cast<const emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer);
		source.Copy(dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*copy.m_pIBuffer));
		return copy;
	}



	// History:
	bool InstanceBufferResource::HasHistory() const
	{
		if (!IsValid())
			return false;
		return dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).HasHistory();
	}
	void InstanceBufferResource::ResetHistory()
	{
		if (!IsValid())
			return;
		dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).ResetHistory();
	}
}