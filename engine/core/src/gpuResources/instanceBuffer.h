#pragma once
#include "buffer.h"
#include "emberCoreExport.h"
#include <cstdint>
#include <string>



namespace emberCore
{
	// Forward declarations:
	class InstanceBufferResource;
	using InstanceBuffer = ResourceHandle<InstanceBufferResource>;



	/// <summary>
	/// Special double buffer for instancing data.
	/// Buffer copies and history automatically handled by vulkan backend.
	/// </summary>
	class EMBER_CORE_API InstanceBufferResource : public BufferResource
	{
	public: // Methods:
		// Constructor/Destructor:
		InstanceBufferResource();
		explicit InstanceBufferResource(uint32_t count, const std::string& name = {});
		~InstanceBufferResource() override;

		// Non-copyable:
		InstanceBufferResource(const InstanceBufferResource&) = delete;
		InstanceBufferResource& operator=(const InstanceBufferResource&) = delete;

		// Movable:
		InstanceBufferResource(InstanceBufferResource&& other) noexcept;
		InstanceBufferResource& operator=(InstanceBufferResource&& other) noexcept;

		// Copy: (does not maintain history)
		InstanceBufferResource Copy() const;

		// History:
		bool HasHistory() const;
		void ResetHistory();
	};
}