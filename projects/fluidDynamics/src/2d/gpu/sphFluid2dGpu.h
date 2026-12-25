#pragma once
#include "emberEngine.h"
#include "sphFluid2dGpuSolver.h"
using namespace emberCore;
using namespace emberEcs;



// Forward decleration:
namespace emberEditor
{
	struct SphFluid2dGpuEditorWindow;
}



namespace fluidDynamics
{
	class SphFluid2dGpu : public Component
	{
	private: // Members:
		// Management:
		bool m_isRunning = false;
		bool m_reset = false;
		float m_timeScale;
		uint32_t m_timeStep = 0;
		int m_particleCount;
		bool m_gpuSettingsDirty = true;

		// Settings:
		SphFluid2dGpuSolver::Settings m_settings;
		SphFluid2dGpuSolver::Attractor m_attractor;

		// Data:
		SphFluid2dGpuSolver::ScratchData m_scratchData;
		SphFluid2dGpuSolver::ComputeShaders m_computeShaders;
		SphFluid2dGpuSolver::TripleData m_tripleData;
		PhysicsTripleBufferState m_tripleBufferState;
		uint64_t m_pendingResetSessionID = Compute::Physics::invalidPhysicsSessionID;

		// Visuals:
		int m_colorMode;
		float m_initialDistributionRadius;
		float m_visualRadius;
		MeshResource m_particleMesh;
		MeshResource m_ringMesh;
		ForwardMaterialResource m_ringMaterial;
		Material m_particleMaterial;
		CallProperties m_callProperties;

		// Editor Window:
		std::unique_ptr<emberEditor::SphFluid2dGpuEditorWindow> editorWindow;

	public: // Methods:
		// Constructor/Destructor:
		SphFluid2dGpu();
		~SphFluid2dGpu();

		// Reflection callback:
		void RegisterReflection() override;

		// Overrides:
		void OnCreate() override;
		void Start() override;
		void FixedUpdate() override;
		void Update() override;

		// Setters:
		void Reset();
		void SetIsRunning(bool isRunning);
		void SetTimeScale(float timeScale);
		void SetUseHashGridOptimization(bool useGridOptimization);
		void SetParticleCount(int particleCount);
		void SetEffectRadius(float effectRadius);
		void SetMass(float mass);
		void SetViscosity(float viscosity);
		void SetSurfaceTension(float surfaceTension);
		void SetCollisionDampening(float collisionDampening);
		void SetTargetDensity(float targetDensity);
		void SetPressureMultiplier(float pressureMultiplier);
		void SetNearPressureRatio(float nearPressureRatio);
		void SetGravity(float gravity);
		void SetMaxVelocity(float maxVelocity);
		void SetFluidBounds(const Bounds& bounds);
		void SetAttractorRadius(float attractorRadius);
		void SetAttractorStrength(float attractorStrength);
		void SetAttractorState(int attractorState);
		void SetAttractorPoint(const Float2& attractorPoint);
		void SetColorMode(int colorMode);
		void SetInitialDistributionRadius(float initialDistributionRadius);
		void SetVisualRadius(float visualRadius);

		// Getters:
		bool GetIsRunning() const;
		float GetTimeScale() const;
		bool GetUseGridOptimization() const;
		uint32_t GetTimeStep() const;
		int GetParticleCount() const;
		float GetEffectRadius() const;
		float GetMass() const;
		float GetViscosity() const;
		float GetSurfaceTension() const;
		float GetCollisionDampening() const;
		float GetTargetDensity() const;
		float GetPressureMultiplier() const;
		float GetNearPressureRatio() const;
		float GetGravity() const;
		float GetMaxVelocity() const;
		Bounds GetFluidBounds() const;
		float GetAttractorRadius() const;
		float GetAttractorStrength() const;
		int GetColorMode() const;
		float GetInitialDistributionRadius() const;
		float GetVisualRadius() const;

		// Debugging:
		void Print();

	private: // Methods:
		void UpdateParticleMesh();
		void UpdateRingMesh();
		void ApplyGpuSettings();
		void DispatchReset();
	};
}