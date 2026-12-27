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
		: BufferResource(GpuResourceFactory::CreateInstanceBuffer(count), name, emberCommon::BufferUsage::storage)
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
		if (IsEmpty())
			return {};

		InstanceBufferResource copy(GetCount(), GetName());
		CopyContentTo(copy);
		return copy;
	}



	// History:
	bool InstanceBufferResource::HasHistory() const
	{
		if (IsEmpty())
			return false;
		return dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).HasHistory();
	}
	void InstanceBufferResource::ResetHistory()
	{
		if (IsEmpty())
			return;
		dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*m_pIBuffer).ResetHistory();
	}
}