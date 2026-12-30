#include "meshRenderer.h"
#include "assetManager.h"
#include "copyContext.h"
#include "gizmo.h"
#include "reflection.h"
#include "renderer.h"
#include "transform.h"
#include <array>
using namespace emberCore;



namespace emberEcs
{
	// SubmeshProperties:
	// Public Methods:
	MeshRenderer::SubmeshProperties MeshRenderer::SubmeshProperties::Copy(const CopyContext& context) const
	{
		return {context.Remap(material), callProperties.Copy(context.GetResourceMap())};
	}



	// Public Methods:
	// Constructor/Destructor:
	MeshRenderer::MeshRenderer()
	{
		m_castShadows = true;
		m_receiveShadows = true;
		m_cullMode = emberCommon::CullMode::materialDefault;
        m_drawLocalBounds = false;
        m_drawWorldBounds = false;
		m_raycastEnabled = true;
	}
	MeshRenderer::~MeshRenderer()
	{

	}



	// Reflection callback:
	void MeshRenderer::RegisterReflection()
	{
		if (Reflection::IsRegistered<MeshRenderer>())
			return;

		Component::RegisterReflection();
		Reflection::Register<MeshRenderer>()
			.Base<Component>()
			.Property<&MeshRenderer::GetCastShadows, &MeshRenderer::SetCastShadows>("castShadows").Serializable().Inspectable()
			.Property<&MeshRenderer::GetReceiveShadows, &MeshRenderer::SetReceiveShadows>("receiveShadows").Serializable().Inspectable()
			.Property<&MeshRenderer::GetCullMode, &MeshRenderer::SetCullMode>("cullMode").Serializable().Inspectable()
			.Property<&MeshRenderer::m_drawLocalBounds>("drawLocalBounds").Serializable()
			.Property<&MeshRenderer::m_drawWorldBounds>("drawWorldBounds").Serializable()
			.Property<&MeshRenderer::GetMesh>("mesh")
				.Serializable().CopyWith<&MeshRenderer::m_mesh>().Inspectable()
			.Property<&MeshRenderer::GetMaterials, &MeshRenderer::SetMaterials>("materials")
				.Serializable().CopyWith<&MeshRenderer::m_submeshProperties>().Inspectable().ReadOnly()
			.Property<&MeshRenderer::GetRaycastEnabled, &MeshRenderer::SetRaycastEnabled>("raycastEnabled").Serializable().Inspectable();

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
	void MeshRenderer::SetCastShadows(bool castShadows)
	{
		m_castShadows = castShadows;
	}
	void MeshRenderer::SetReceiveShadows(bool receiveShadows)
	{
		m_receiveShadows = receiveShadows;
	}
	void MeshRenderer::SetCullMode(emberCommon::CullMode cullMode)
	{
		m_cullMode = cullMode;
	}
	void MeshRenderer::SetMesh(Mesh mesh)
	{
		// The previous mesh may have expired since the last submesh sync.
		if (!m_mesh.IsValid())
			m_submeshProperties.clear();
		m_mesh = mesh;
		SyncSubmeshProperties();
	}
	void MeshRenderer::SetMaterial(Material material, uint32_t submeshIndex)
	{
		SyncSubmeshProperties();
		if (submeshIndex >= m_submeshProperties.size())
			return;
		AssignMaterial(submeshIndex, material);
	}
	void MeshRenderer::SetMaterials(const std::vector<Material>& materials)
	{
		SyncSubmeshProperties();
		if (m_submeshProperties.empty())
			return;
		Material errorMaterial = AssetManager::GetErrorMaterial();
		for (size_t submeshIndex = 0; submeshIndex < m_submeshProperties.size(); submeshIndex++)
			AssignMaterial(static_cast<uint32_t>(submeshIndex), submeshIndex < materials.size() ? materials[submeshIndex] : errorMaterial);
	}
	void MeshRenderer::SetRaycastEnabled(bool raycastEnabled)
	{
		m_raycastEnabled = raycastEnabled;
	}



	// Getters:
	Bounds MeshRenderer::GetLocalBounds() const
	{
		const MeshResource* pMesh = m_mesh.Get();
		return pMesh != nullptr ? pMesh->GetBounds() : Bounds();
	}
	Bounds MeshRenderer::GetWorldBounds() const
	{
		const MeshResource* pMesh = m_mesh.Get();
		if (pMesh == nullptr)
			return Bounds();

		std::array<Float3, 8> localCorners = pMesh->GetBounds().GetCorners();
		std::array<Float3, 8> worldCorners;
		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		for (std::size_t i = 0; i < worldCorners.size(); i++)
			worldCorners[i] = Float3(localToWorldMatrix * Float4(localCorners[i], 1.0f));
		return Bounds(worldCorners.data());
	}
	bool MeshRenderer::HasMesh() const
	{
		return m_mesh.IsValid();
	}
	bool MeshRenderer::GetCastShadows() const
	{
		return m_castShadows;
	}
	bool MeshRenderer::GetReceiveShadows() const
	{
		return m_receiveShadows;
	}
	emberCommon::CullMode MeshRenderer::GetCullMode() const
	{
		return m_cullMode;
	}
	Mesh MeshRenderer::GetMesh() const
	{
		return m_mesh;
	}
	Material MeshRenderer::GetMaterial(uint32_t submeshIndex) const
	{
		SyncSubmeshProperties();
		if (submeshIndex >= m_submeshProperties.size())
			return AssetManager::GetErrorMaterial();
		return m_submeshProperties[submeshIndex].material;
	}
	std::vector<Material> MeshRenderer::GetMaterials() const
	{
		SyncSubmeshProperties();
		std::vector<Material> materials;
		materials.reserve(m_submeshProperties.size());
		for (const SubmeshProperties& submeshProperties : m_submeshProperties)
			materials.push_back(submeshProperties.material);
		return materials;
	}
	CallProperties& MeshRenderer::GetCallProperties(uint32_t submeshIndex)
	{
		SyncSubmeshProperties();
		return m_submeshProperties.at(submeshIndex).callProperties;
	}
	bool MeshRenderer::GetRaycastEnabled() const
	{
		return m_raycastEnabled;
	}



	// Overrides:
	void MeshRenderer::OnCreate()
	{
		SyncSubmeshProperties();
	}
	void MeshRenderer::Update()
	{
		// The mesh may have expired or changed its submesh count since SetMesh().
		SyncSubmeshProperties();
		if (m_submeshProperties.empty())
			return;

		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		for (uint32_t submeshIndex = 0; submeshIndex < m_submeshProperties.size(); submeshIndex++)
		{
			SubmeshProperties& submeshProperties = m_submeshProperties[submeshIndex];
			DrawData drawData(localToWorldMatrix, m_mesh, submeshProperties.material, m_receiveShadows, m_castShadows, m_cullMode);
			Renderer::DrawSubmesh(drawData, submeshIndex, submeshProperties.callProperties);
		}
		if (m_drawLocalBounds)
			Gizmo::DrawBounds(localToWorldMatrix, GetLocalBounds());
		if (m_drawWorldBounds)
			Gizmo::DrawBounds(Float4x4::identity, GetWorldBounds());
	}



	// Private Methods:
	// Submesh properties:
	void MeshRenderer::SyncSubmeshProperties() const
	{
		// The material behind a handle can be replaced by one with another shader.
		// If it isnt compatible, create new callProperties:
		for (SubmeshProperties& submeshProperties : m_submeshProperties)
		{
			if (submeshProperties.material.IsValidAndNotEmpty() && !submeshProperties.callProperties.IsCompatible(submeshProperties.material))
				submeshProperties.callProperties = CallProperties(submeshProperties.material);
		}

		// An empty mesh may still receive its geometry. Keep the assigned materials until then:
		const MeshResource* pMesh = m_mesh.Get();
		if (pMesh != nullptr && pMesh->IsEmpty() && !m_submeshProperties.empty())
			return;

		// Slot count follows the submesh count of the mesh. New slots use the error material until a material is assigned:
		size_t submeshCount = pMesh != nullptr ? pMesh->GetSubmeshCount() : 0;
		size_t oldCount = m_submeshProperties.size();
		if (submeshCount == oldCount)
			return;

		m_submeshProperties.resize(submeshCount);
		if (submeshCount < oldCount)
			return;

		Material errorMaterial = AssetManager::GetErrorMaterial();
		for (size_t submeshIndex = oldCount; submeshIndex < submeshCount; submeshIndex++)
		{
			m_submeshProperties[submeshIndex].material = errorMaterial;
			m_submeshProperties[submeshIndex].callProperties = CallProperties(errorMaterial);
		}
	}
	void MeshRenderer::AssignMaterial(uint32_t submeshIndex, Material material)
	{
		// Invalid materials fall back to the error material.
		// CallProperties are bound to a material and only rebuilt when it changes:
		Material resolvedMaterial = material.IsValid() ? material : AssetManager::GetErrorMaterial();
		SubmeshProperties& submeshProperties = m_submeshProperties[submeshIndex];
		if (submeshProperties.material == resolvedMaterial)
			return;
		submeshProperties.material = resolvedMaterial;
		submeshProperties.callProperties = CallProperties(resolvedMaterial);
	}
}