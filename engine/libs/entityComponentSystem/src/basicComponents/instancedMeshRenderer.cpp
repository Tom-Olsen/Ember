#include "instancedMeshRenderer.h"
#include "materialManager.h"
#include "mesh.h"
#include "reflection.h"
#include "renderer.h"
#include "transform.h"
using namespace emberCore;



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	InstancedMeshRenderer::InstancedMeshRenderer(uint32_t instanceCount)
		: m_instanceBuffer(instanceCount, "InstancedMeshRenderer")
	{
		m_castShadows = true;
		m_receiveShadows = true;
		m_cullMode = emberCommon::CullMode::materialDefault;

		m_pMesh = nullptr;
		m_material = MaterialManager::TryGetMaterial("errorMaterial");
		m_callProperties = CallProperties(m_material);
	}
	InstancedMeshRenderer::InstancedMeshRenderer(const InstancedMeshRenderer& other)
		: Component(other)
		, m_castShadows(other.m_castShadows)
		, m_receiveShadows(other.m_receiveShadows)
		, m_cullMode(other.m_cullMode)
		, m_pMesh(other.m_pMesh)
		, m_material(other.m_material)
		, m_instanceBuffer(other.m_instanceBuffer.Copy())
		, m_callProperties(other.m_callProperties.Copy())
	{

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
			.Property<&InstancedMeshRenderer::GetCastShadows, &InstancedMeshRenderer::SetCastShadows>("castShadows").Inspectable()
			.Property<&InstancedMeshRenderer::GetReceiveShadows, &InstancedMeshRenderer::SetReceiveShadows>("receiveShadows").Inspectable()
			.Property<&InstancedMeshRenderer::GetCullMode, &InstancedMeshRenderer::SetCullMode>("cullMode").Inspectable()
			.Property<&InstancedMeshRenderer::GetMeshPointer>("mesh").Inspectable()
			.Property<&InstancedMeshRenderer::GetMaterial, &InstancedMeshRenderer::SetMaterial>("material").Inspectable().ReadOnly();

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
		if (instanceCount == m_instanceBuffer.GetCount())
			return;
		m_instanceBuffer = InstanceBuffer(instanceCount, m_instanceBuffer.GetName());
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
		if (m_material.GetName() != material.GetName())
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
	void InstancedMeshRenderer::Update()
	{
		if (!m_pMesh)
			return;

		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		DrawData drawData(localToWorldMatrix, *m_pMesh, m_material, m_instanceBuffer.GetCount(), &m_instanceBuffer, m_receiveShadows, m_castShadows, m_cullMode);
		Renderer::DrawMesh(drawData, m_callProperties);
	}



	// Private Methods:
	const Mesh* InstancedMeshRenderer::GetMeshPointer() const
	{
		return m_pMesh;
	}
}