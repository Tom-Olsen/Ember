#include "drawData.h"



namespace emberCore
{
	// Public Methods:
	// Constructors:
	DrawData::DrawData(const Float4x4& localToWorldMatrix, Mesh mesh, const Material& material)
		: localToWorldMatrix(localToWorldMatrix)
		, mesh(mesh)
		, material(material)
	{

	}
	DrawData::DrawData(const Float4x4& localToWorldMatrix, Mesh mesh, const Material& material, bool receiveShadows, bool castShadows, emberCommon::CullMode cullMode)
		: localToWorldMatrix(localToWorldMatrix)
		, mesh(mesh)
		, material(material)
		, receiveShadows(receiveShadows)
		, castShadows(castShadows)
		, cullMode(cullMode)
	{

	}
	DrawData::DrawData(const Float4x4& localToWorldMatrix, Mesh mesh, const Material& material, uint32_t instanceCount, InstanceBuffer instanceBuffer)
		: localToWorldMatrix(localToWorldMatrix)
		, mesh(mesh)
		, material(material)
		, instanceCount(instanceCount)
		, instanceBuffer(instanceBuffer)
	{
		
	}
	DrawData::DrawData(const Float4x4& localToWorldMatrix, Mesh mesh, const Material& material, uint32_t instanceCount, InstanceBuffer instanceBuffer, bool receiveShadows, bool castShadows, emberCommon::CullMode cullMode)
		: localToWorldMatrix(localToWorldMatrix)
		, mesh(mesh)
		, material(material)
		, instanceCount(instanceCount)
		, instanceBuffer(instanceBuffer)
		, receiveShadows(receiveShadows)
		, castShadows(castShadows)
		, cullMode(cullMode)
	{

	}
}