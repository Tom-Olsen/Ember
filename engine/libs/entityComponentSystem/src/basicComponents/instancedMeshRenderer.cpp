#include "instancedMeshRenderer.h"
#include "mesh.h"
#include "reflection.h"
#include "renderer.h"
#include "transform.h"
using namespace emberCore;



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	InstancedMeshRenderer::InstancedMeshRenderer()
	{
		m_castShadows = true;
		m_receiveShadows = true;
		m_cullMode = emberCommon::CullMode::materialDefault;
		m_pMesh = nullptr;
	}
	InstancedMeshRenderer::~InstancedMeshRenderer()
	{

	}



	// Reflection callback:
	void InstancedMeshRenderer::RegisterReflection()
	{
		if (Reflection::IsRegistered<InstancedMeshRenderer>())
			return;

		Component::RegisterReflection();
		Reflection::Register<InstancedMeshRenderer>()
			.Base<Component>()
			.Property<&InstancedMeshRenderer::GetInstanceCount, &InstancedMeshRenderer::SetInstanceCount>("instanceCount").Inspectable()
			.Property<&InstancedMeshRenderer::m_instanceBuffer>("instanceBuffer").Serializable()
			.Property<&InstancedMeshRenderer::GetCastShadows, &InstancedMeshRenderer::SetCastShadows>("castShadows").Serializable().Inspectable()
			.Property<&InstancedMeshRenderer::GetReceiveShadows, &InstancedMeshRenderer::SetReceiveShadows>("receiveShadows").Serializable().Inspectable()
			.Property<&InstancedMeshRenderer::GetCullMode, &InstancedMeshRenderer::SetCullMode>("cullMode").Serializable().Inspectable()
			.Property<&InstancedMeshRenderer::GetMeshPointer>("mesh")
				.Serializable().CopyWith<&InstancedMeshRenderer::m_pMesh>().Inspectable()
			.Property<&InstancedMeshRenderer::GetMaterial, &InstancedMeshRenderer::SetMaterial>("material")
				.Serializable().CopyWith<&InstancedMeshRenderer::m_material>().Inspectable().ReadOnly()
			.Property<&InstancedMeshRenderer::m_callProperties>("callProperties").Serializable();

		if (!Reflection::IsRegistered<emberCommon::CullMode>())
		{
			Reflection::Register<emberCommon::CullMode>()
				.EnumValue<emberCommon::CullMode::none>("None")
				.EnumValue<emberCommon::CullMode::front>("Front")
				.EnumValue<emberCommon::CullMode::back>("Back")
				.EnumValue<emberCommon::CullMode::both>("Both")
				.EnumValue<emberCommon::CullMode::materialDefault>("Material Default");
		}
	}



	// Setter:
	void InstancedMeshRenderer::SetInstanceCount(uint32_t instanceCount)
	{
		if (!m_instanceBuffer.IsValid() || instanceCount != m_instanceBuffer.GetCount())
			m_instanceBuffer = InstanceBuffer(instanceCount);
	}
	void InstancedMeshRenderer::SetCastShadows(bool castShadows)
	{
		m_castShadows = castShadows;
	}
	void InstancedMeshRenderer::SetReceiveShadows(bool receiveShadows)
	{
		m_receiveShadows = receiveShadows;
	}
	void InstancedMeshRenderer::SetCullMode(emberCommon::CullMode cullMode)
	{
		m_cullMode = cullMode;
	}
	void InstancedMeshRenderer::SetMesh(Mesh& mesh)
	{
		m_pMesh = &mesh;
	}
	void InstancedMeshRenderer::SetMaterial(const Material& material)
	{
		if (!m_material.IsValid() || m_material.GetName() != material.GetName())
		{
			m_material = material;
			m_callProperties = CallProperties{ material };
		}
	}



	// Getters:
	uint32_t InstancedMeshRenderer::GetInstanceCount() const
	{
		return m_instanceBuffer.GetCount();
	}
	bool InstancedMeshRenderer::GetCastShadows() const
	{
		return m_castShadows;
	}
	bool InstancedMeshRenderer::GetReceiveShadows() const
	{
		return m_receiveShadows;
	}
	emberCommon::CullMode InstancedMeshRenderer::GetCullMode() const
	{
		return m_cullMode;
	}
	Mesh& InstancedMeshRenderer::GetMesh()
	{
		return *m_pMesh;
	}
	Material& InstancedMeshRenderer::GetMaterial()
	{
		return m_material;
	}
	InstanceBuffer& InstancedMeshRenderer::GetInstanceBuffer()
	{
		return m_instanceBuffer;
	}
	CallProperties& InstancedMeshRenderer::GetCallProperties()
	{
		return m_callProperties;
	}



	// Overrides:
	void InstancedMeshRenderer::OnCreate()
	{
		if (!m_instanceBuffer.IsValid())
			m_instanceBuffer = InstanceBuffer(1);
	}
	void InstancedMeshRenderer::Update()
	{
		if (!m_pMesh)
			return;

		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		DrawData drawData(localToWorldMatrix, *m_pMesh, m_material, GetInstanceCount(), &m_instanceBuffer, m_receiveShadows, m_castShadows, m_cullMode);
		Renderer::DrawMesh(drawData, m_callProperties);
	}



	// Private Methods:
	const Mesh* InstancedMeshRenderer::GetMeshPointer() const
	{
		return m_pMesh;
	}
}