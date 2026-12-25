#pragma once
#include "commonVertexMemoryLayout.h"
#include "commonSubmesh.h"
#include "emberMath.h"
#include <string>
#include <vector>



namespace emberBackendInterface
{
    class IMesh
    {
	public: // Methods:
		// Virtual destructor for v-table:
		virtual ~IMesh() = default;

		// Setters:
		//virtual void SetMeshType(MeshType type);
		virtual void SetDebugName(const std::string& name) = 0;

		// Getters:
		//virtual MeshType GetMeshType() const;
		virtual emberCommon::VertexMemoryLayout GetVertexMemoryLayout() const = 0;

		// Update GPU buffers:
		virtual void UpdateVertexBuffer(const std::vector<Float3>& positions, std::vector<Float3>* pNormals, std::vector<Float3>* pTangents, std::vector<Float4>* pColors, std::vector<Float4>* pUvs, emberCommon::VertexMemoryLayout vertexMemoryLayout) = 0;
		virtual void UpdateVertexBuffer(const std::vector<Float3>& positions, std::vector<Float3>* pNormals, std::vector<Float3>* pTangents, std::vector<Float4>* pColors, std::vector<Float4>* pUvs) = 0;
		virtual void UpdateIndexBuffer(const std::vector<Uint3>& triangles, const std::vector<emberCommon::Submesh>& submeshes, const emberMath::Bounds& bounds, uint32_t vertexCount = 0) = 0;
    };
}