#pragma once
#include "emberEngine.h"



namespace emberEngine
{
	class DrawMeshData : public emberEcs::Component
	{
	private: // Members:
		emberCore::MeshHandle m_sphereMesh;
		emberCore::MeshHandle m_arrowMesh;
		emberCore::Material m_material;
		emberEcs::ComponentHandle<emberEcs::MeshRenderer> m_meshRenderer;
		emberCore::CallProperties m_callProperties[3];

	public: // Methods:
		// Constructor/Destructor:
		DrawMeshData();
		~DrawMeshData();

		// Reflection callback:
		void RegisterReflection() override;

		// Overrides:
		void OnCreate() override;
		void Start() override;
		void LateUpdate() override;
	};
}