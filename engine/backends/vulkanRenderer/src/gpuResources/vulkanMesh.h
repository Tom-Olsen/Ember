#pragma once
#include "commonSubmesh.h"
#include "commonVertexMemoryLayout.h"
#include "emberMath.h"
#include "iMesh.h"
#include "vulkanRendererExport.h"
#include <memory>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>



namespace vulkanRendererBackend
{
	// Forward declarations:
	class IndexBuffer;
	class StagingBuffer;
	class VertexBuffer;



	/// <summary>
	/// Mesh class does not guarantee validity of the mesh data. It only provides GPU resources for rendering.
	/// </summary>
	class VULKAN_RENDERER_API Mesh : public emberBackendInterface::IMesh
	{
	public: // Enums/Structs:
	    struct Vertex
	    {
	    	Float3 position;
	    	Float3 normal;
	    	Float3 tangent;
	    	Float4 color;
	    	Float4 uv;
	    };
        enum class VertexAttribute : uint32_t
        {
            position = 0,
            normal = 1,
            tangent = 2,
            color = 3,
            uv = 4
        };

	private: // Members:
		std::string m_debugName = "Mesh";
		VkIndexType m_vkIndexType = VK_INDEX_TYPE_UINT16;
		emberCommon::VertexMemoryLayout m_vertexMemoryLayout = emberCommon::VertexMemoryLayout::interleaved;
		std::unique_ptr<StagingBuffer> m_pVertexStagingBuffer;
		std::unique_ptr<StagingBuffer> m_pIndexStagingBuffer;
		std::vector<emberCommon::Submesh> m_stagingSubmeshes;
		emberMath::Bounds m_stagingBounds;
		std::vector<std::unique_ptr<VertexBuffer>> m_pVertexBuffers;
		std::vector<std::unique_ptr<IndexBuffer>> m_pIndexBuffers;
		std::vector<std::vector<emberCommon::Submesh>> m_submeshes;
		std::vector<emberMath::Bounds> m_bounds;
		std::vector<std::vector<VkBuffer>> m_buffersCache;
		std::vector<std::vector<VkDeviceSize>> m_offsetsCache;

	public: // Methods:
		// Constructors/Destructor:
		Mesh();
		~Mesh();

		// Non-copyable:
		Mesh(const Mesh& other) = delete;
		Mesh& operator=(const Mesh& other) = delete;

		// Movable:
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;

		// Setters:
		//void SetMeshType(MeshType type) override;
		void SetDebugName(const std::string& name) override;

		// Getters:
		//MeshType GetMeshType() const override;
		emberCommon::VertexMemoryLayout GetVertexMemoryLayout() const override;

		// Update GPU buffers:
		void UpdateVertexBuffer(const std::vector<Float3>& positions, std::vector<Float3>* pNormals, std::vector<Float3>* pTangents, std::vector<Float4>* pColors, std::vector<Float4>* pUvs, emberCommon::VertexMemoryLayout vertexMemoryLayout) override;
		void UpdateVertexBuffer(const std::vector<Float3>& positions, std::vector<Float3>* pNormals, std::vector<Float3>* pTangents, std::vector<Float4>* pColors, std::vector<Float4>* pUvs) override;
		void UpdateIndexBuffer(const std::vector<Uint3>& triangles, const std::vector<emberCommon::Submesh>& submeshes, const emberMath::Bounds& bounds, uint32_t vertexCount = 0) override;

		// Backend only getters:
		uint32_t GetVertexCount() const;
		uint32_t GetIndexCount() const;
		emberCommon::Submesh GetSubmesh(uint32_t submeshIndex) const;
		VkIndexType GetVkIndexType() const;
		const VertexBuffer* GetVertexBuffer() const;
		const VertexBuffer* GetVertexBuffer(uint32_t frameIndex) const;
		const IndexBuffer* GetIndexBuffer() const;
		const IndexBuffer* GetIndexBuffer(uint32_t frameIndex) const;
		const VkBuffer* GetVkBuffers() const;
		const VkDeviceSize* GetOffsets() const;
		uint32_t GetVertexBindingCount() const;

		// Record mesh updates:
		void RecordUpdateCommand(VkCommandBuffer vkCommandBuffer, uint32_t frameIndex);
		
	private:
		void QueueUpdateIfReady();
		void UpdateBufferCache(uint32_t frameIndex, uint32_t vertexCount);
		void UpdateBufferDebugNames(uint32_t frameIndex);
		template<typename T>
		void WriteArrayToVertexStagingBuffer(const T* pSrc, size_t count, size_t offset, const T& defaultValue);
	};
}