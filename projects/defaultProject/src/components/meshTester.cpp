#include "meshTester.h"
#include "meshRenderer.h"
#include "reflection.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberCommon;



namespace emberEngine
{
	// Public Methods:
	// Constructor/Destructor:
	MeshTester::MeshTester()
	{
		
	}
	MeshTester::~MeshTester()
	{

	}



	// Reflection callback:
	void MeshTester::RegisterReflection()
	{
		if (Reflection::IsRegistered<MeshTester>())
			return;

		Component::RegisterReflection();
		Reflection::Register<MeshTester>()
			.Base<Component>()
			.Property<&MeshTester::m_meshes>("meshes").Serializable();
	}



	// Setters:
	void MeshTester::AddMesh(Mesh* pMesh)
	{
		m_meshes.push_back(pMesh);
	}



	// Overrides:
	void MeshTester::Start()
	{
		m_meshRenderer = GetComponent<MeshRenderer>();
		MeshRenderer* pMeshRenderer = m_meshRenderer.Get();
		if (pMeshRenderer != nullptr && !m_meshes.empty())
			pMeshRenderer->SetMesh(*m_meshes[m_index]);
	}
	void MeshTester::Update()
	{
		MeshRenderer* pMeshRenderer = m_meshRenderer.Get();
		if (pMeshRenderer == nullptr || m_meshes.empty())
			return;

		if (EventSystem::KeyDown(Input::Key::Plus))
		{
			m_index = (m_index + 1) % m_meshes.size();
			pMeshRenderer->SetMesh(*m_meshes[m_index]);
		}
		if (EventSystem::KeyDown(Input::Key::Minus))
		{
			m_index = (m_index + m_meshes.size() - 1) % m_meshes.size();
			pMeshRenderer->SetMesh(*m_meshes[m_index]);
		}
	}
}