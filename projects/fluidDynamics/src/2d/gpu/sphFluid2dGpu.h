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
	private: // Enums:
		enum class BenchmarkState
		{
			idle,
			waitingForReset,
			running
		};

	private: // Members:
		// Management:
		bool m_isRunning = false;
		bool m_reset = false;
		float m_timeScale;			// increases the number of timesteps per fixedDeltaTime physics timestep. E.g. m_timeScale = 2.0f, means 2 full simulation steps per fixed update.
		float m_physicsTimeScale;	// gets multiplied to certain values physical quantities to make the physics itself interact faster.
		uint32_t m_timeStep = 0;
		int m_particleCount;
		float m_initialDistributionRadius;
		Float2 m_initialDistributionPosition;
		bool m_gpuSettingsDirty = true;

		// Benchmark:
		static constexpr double benchmarkDuration = 10.0;
		BenchmarkState m_benchmarkState = BenchmarkState::idle;
		bool m_benchmarkCameraControllerWasEnabled = false;
		double m_benchmarkElapsedTime = 0.0;
		double m_benchmarkMinFps = 0.0;
		double m_benchmarkMaxFps = 0.0;
		uint64_t m_benchmarkFrameCount = 0;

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
		// Management:
		void Reset();
		void SetIsRunning(bool isRunning);
		void SetUseHashGridOptimization(bool useGridOptimization);
		void SetFluidBounds(const RotatedBounds& bounds);
		// Time:
		void SetTimeScale(float timeScale);
		void SetPhysicsTimeScale(float physicsTimeScale);
		void SetSolverType(SphFluid2dGpuSolver::SolverType solverType);
		// Fluid:
		void SetParticleCount(int particleCount);
		void SetInitialDistributionRadius(float initialDistributionRadius);
		void SetInitialDistributionPosition(const Float2& initialDistributionPosition);
		void SetEffectRadius(float effectRadius);
		void SetMass(float mass);
		void SetViscosity(float viscosity);
		void SetSurfaceTension(float surfaceTension);
		void SetCollisionDampening(float collisionDampening);
		void SetTargetDensity(float targetDensity);
		void SetPressureMultiplier(float pressureMultiplier);
		void SetNearPressureRatio(float nearPressureRatio);
		void SetMaxVelocity(float maxVelocity);
		// Forces:
		void SetGravity(float gravity);
		void SetAttractorRadius(float attractorRadius);
		void SetAttractorStrength(float attractorStrength);
		void SetAttractorState(int attractorState);
		void SetAttractorPoint(const Float2& attractorPoint);
		// Visuals:
		void SetColorMode(int colorMode);
		void SetVisualRadius(float visualRadius);

		// Getters:
		// Management:
		bool GetIsRunning() const;
		bool GetUseGridOptimization() const;
		RotatedBounds GetFluidBounds() const;
		// Benchmark:
		bool GetIsBenchmarking() const;
		double GetBenchmarkRemainingTime() const;
		// Time:
		float GetTimeScale() const;
		float GetPhysicsTimeScale() const;
		uint32_t GetTimeStep() const;
		SphFluid2dGpuSolver::SolverType GetSolverType() const;
		// Fluid:
		int GetParticleCount() const;
		float GetInitialDistributionRadius() const;
		Float2 GetInitialDistributionPosition() const;
		float GetEffectRadius() const;
		float GetMass() const;
		float GetViscosity() const;
		float GetSurfaceTension() const;
		float GetCollisionDampening() const;
		float GetTargetDensity() const;
		float GetPressureMultiplier() const;
		float GetNearPressureRatio() const;
		float GetMaxVelocity() const;
		// Forces:
		float GetGravity() const;
		float GetAttractorRadius() const;
		float GetAttractorStrength() const;
		int GetAttractorState() const;
		Float2 GetAttractorPoint() const;
		// Visuals:
		int GetColorMode() const;
		float GetVisualRadius() const;

		// Debugging:
		void Benchmark();
		void Print();

	private: // Methods:
		// Benchmark:
		void UpdateBenchmark();
		void EndBenchmark();

		// Simulation:
		static RotatedBounds ToSimulationPlane(const RotatedBounds& bounds);
		SphFluid2dGpuSolver::Settings GetSimulationSettings() const;	// settings scaled by the physics time scale.
		SphFluid2dGpuSolver::Attractor GetSimulationAttractor() const;

		// Reset and rendering:
		void UpdateParticleMesh();
		void UpdateRingMesh();
		void DispatchReset();
	};
}