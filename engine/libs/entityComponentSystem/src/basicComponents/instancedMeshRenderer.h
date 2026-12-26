#pragma once
#include "component.h"
#include "callProperties.h"
#include "commonCullMode.h"
#include "instanceBuffer.h"
#include "material.h"
#include "mesh.h"
#include <cstdint>



namespace emberEcs
{
	class InstancedMeshRenderer : public Component
	{
	private: // Members:
		bool m_castShadows;
		bool m_receiveShadows;
		emberCommon::CullMode m_cullMode;
		emberCore::Mesh m_mesh;
		emberCore::Material m_material;
		emberCore::InstanceBufferResource m_instanceBuffer;
		emberCore::CallProperties m_callProperties;

	public: // Methods:
		// Constructor/Destructor:
		InstancedMeshRenderer();
		~InstancedMeshRenderer();

		// Reflection callback:
		void RegisterReflection() override;
		
		// Setter:
		void SetInstanceCount(uint32_t instanceCount);
		void SetCastShadows(bool castShadows);
		void SetReceiveShadows(bool receiveShadows);
		void SetCullMode(emberCommon::CullMode cullMode);
		void SetMesh(emberCore::Mesh mesh);
		void SetMaterial(emberCore::Material material);

		// Getters:
		uint32_t GetInstanceCount() const;
		bool GetCastShadows() const;
		bool GetReceiveShadows() const;
		emberCommon::CullMode GetCullMode() const;
		emberCore::Mesh GetMesh() const;
		emberCore::Material GetMaterial() const;
		emberCore::InstanceBuffer GetInstanceBuffer();
		emberCore::CallProperties& GetCallProperties();

		// Overrides:
		void OnCreate() override;
		void Update() override;

	private: // Methods:
		// Call properties:
		void SyncCallProperties();
	};
}