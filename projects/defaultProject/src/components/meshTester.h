#pragma once
#include "emberEngine.h"



namespace emberEngine
{
	class MeshTester : public emberEcs::Component
	{
	private: // Members:
		std::vector<emberCore::Mesh*> m_meshes;
		emberEcs::ComponentHandle<emberEcs::MeshRenderer> m_meshRenderer;
		size_t m_index = 0;

	public: // Methods:
		// Constructor/Destructor:
		explicit MeshTester(emberEcs::ComponentHandle<emberEcs::MeshRenderer> meshRenderer);
		~MeshTester();

		// Reflection callback:
		void RegisterReflection() override;

		void AddMesh(emberCore::Mesh* pMesh);

		// Overrides:
		void Start() override;
		void Update() override;
	};
}