#pragma once
#include "emberEngine.h"



namespace emberEngine
{
	class MeshTester : public emberEcs::Component
	{
	private: // Members:
		std::vector<emberCore::MeshHandle> m_meshes;
		emberEcs::ComponentHandle<emberEcs::MeshRenderer> m_meshRenderer;
		size_t m_index = 0;

	public: // Methods:
		// Constructor/Destructor:
		MeshTester();
		~MeshTester();

		// Reflection callback:
		void RegisterReflection() override;

		// Setters:
		void AddMesh(emberCore::MeshHandle mesh);

		// Overrides:
		void Start() override;
		void Update() override;
	};
}