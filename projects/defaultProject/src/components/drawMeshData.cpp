#include "drawMeshData.h"
#include "meshRenderer.h"
#include "reflection.h"
using namespace emberCore;
using namespace emberEcs;



namespace emberEngine
{
	// Public Methods:
	// Constructor/Destructor:
	DrawMeshData::DrawMeshData()
	{
		
	}
	DrawMeshData::~DrawMeshData()
	{
		
	}



	// Reflection callback:
	void DrawMeshData::RegisterReflection()
	{
		if (Reflection::IsRegistered<DrawMeshData>())
			return;

		Component::RegisterReflection();
		Reflection::Register<DrawMeshData>().Base<Component>();
	}



	// Overrides:
	void DrawMeshData::OnCreate()
	{
		if (MeshResource* pSphereMesh = MeshManager::TryGetMesh("cubeSphere"))
			m_sphereMesh = pSphereMesh->GetHandle();
		if (MeshResource* pArrowMesh = MeshManager::TryGetMesh("arrowFlat"))
			m_arrowMesh = pArrowMesh->GetHandle();
		m_material = MaterialManager::TryGetMaterial("pbrDeferredGeometryMaterial");
	}
	void DrawMeshData::Start()
	{
		m_meshRenderer = GetComponent<MeshRenderer>();
	}
	void DrawMeshData::LateUpdate()
	{
		MeshRenderer* pMeshRenderer = m_meshRenderer.Get();
		if (pMeshRenderer == nullptr)
			return;

		const MeshResource* pMesh = pMeshRenderer->GetMesh().Get();
		const MeshResource* pSphereMesh = m_sphereMesh.Get();
		const MeshResource* pArrowMesh = m_arrowMesh.Get();
		if (pMesh == nullptr || pSphereMesh == nullptr || pArrowMesh == nullptr)
			return;
		if (pMesh->GetNormals().size() != pMesh->GetVertexCount() || pMesh->GetTangents().size() != pMesh->GetVertexCount())
			return;

		bool receiveShadows = false;
		bool castShadows = false;

		// Transformation matrices:
		Float4x4 localToWorld = GetTransform()->GetLocalToWorldMatrix();
		Float4x4 normalMatrix = GetTransform()->GetLocalToWorldNormalMatrix();

		for (uint32_t i = 0; i < pMesh->GetVertexCount(); i++)
		{
			// Local space data:
			Float3 localPosition = pMesh->GetPositions()[i] + 0.05f * pMesh->GetNormals()[i];
			Float3 localNormal = pMesh->GetNormals()[i];
			Float3 localTangent = pMesh->GetTangents()[i];

			// World space data:
			Float3 worldPosition = Float3(localToWorld * Float4(localPosition, 1.0f));
			Float3 worldNormal = Float3(normalMatrix * Float4(localNormal, 0.0f));
			Float3 worldTangent = Float3(normalMatrix * Float4(localTangent, 0.0f));

			// Draw calls:
			DrawData sphereDrawData(Float4x4::TRS(worldPosition, Float3x3::identity, Float3(0.1f)), *pSphereMesh, m_material, receiveShadows, castShadows);
			m_callProperties[0] = Renderer::DrawMesh(sphereDrawData);
			m_callProperties[0].SetValue("SurfaceProperties", "surface_diffuseColor", Float4(0.66f, 0.33f, 0.0f, 1.0f));

			DrawData normalDrawData(Float4x4::TRS(worldPosition, Float3x3::RotateFromTo(Float3::forward, worldNormal), Float3(0.1f)), *pArrowMesh, m_material, receiveShadows, castShadows);
			m_callProperties[1] = Renderer::DrawMesh(normalDrawData);
			m_callProperties[1].SetValue("SurfaceProperties", "surface_diffuseColor", Float4(0.0f, 0.0f, 1.0f, 1.0f));

			DrawData tangentDrawData(Float4x4::TRS(worldPosition, Float3x3::RotateFromTo(Float3::forward, worldTangent), Float3(0.1f)), *pArrowMesh, m_material, receiveShadows, castShadows);
			m_callProperties[2] = Renderer::DrawMesh(tangentDrawData);
			m_callProperties[2].SetValue("SurfaceProperties", "surface_diffuseColor", Float4(1.0f, 0.0f, 0.0f, 1.0f));
		}
	}
}