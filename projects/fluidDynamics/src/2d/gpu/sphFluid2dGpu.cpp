#include "sphFluid2dGpu.h"
#include "logger.h"
#include "reflection.h"
#include "sphFluid2dGpuEditorWindow.h"
#include "world.h"
#include <algorithm>
#include <stdexcept>



namespace fluidDynamics
{
	// Public Methods:
	// Constructor/Destructor:
	SphFluid2dGpu::SphFluid2dGpu()
	{
		// Management:
		m_settings.useHashGridOptimization = true;
		m_settings.fluidBounds = RotatedBounds(Float3::zero, Float3(16.0f, 9.0f, 0.01f));

		// Time:
		m_timeScale = 2.0f;
		m_physicsTimeScale = 1.0f;
		m_settings.solverType = SphFluid2dGpuSolver::SolverType::leapFrog;

		// Fluid:
		m_particleCount = 10000;
		m_initialDistributionRadius = 6.0f;
		m_initialDistributionPosition = Float2::zero;
		m_settings.effectRadius = 0.3f;
		m_settings.mass = 1.0f;
		m_settings.viscosity = 3.0f;
		m_settings.surfaceTension = 0.5f;
		m_settings.collisionDampening = 0.80f;
		m_settings.targetDensity = 25.0f;
		m_settings.pressureMultiplier = 40.0f;
		m_settings.nearPressureRatio = 0.1f;
		m_settings.maxVelocity = 10.0f;

		// Forces:
		m_settings.gravity = 1.0f;
		m_attractor.radius = 3.0f;
		m_attractor.strength = 2.0f;
		m_attractor.state = 0;

		// Visuals:
		m_colorMode = 0;
		m_visualRadius = 0.16f;
	}
	SphFluid2dGpu::~SphFluid2dGpu()
	{
		EndBenchmark();
	}



	// Reflection callback:
	void SphFluid2dGpu::RegisterReflection()
	{
		if (Reflection::IsRegistered<SphFluid2dGpu>())
			return;

		Component::RegisterReflection();
		Reflection::Register<SphFluid2dGpu>()
			.Base<Component>()
			.Property<&SphFluid2dGpu::GetIsRunning, &SphFluid2dGpu::SetIsRunning>("isRunning").Inspectable()
			.Property<&SphFluid2dGpu::GetUseGridOptimization, &SphFluid2dGpu::SetUseHashGridOptimization>("useHashGridOptimization").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetFluidBounds, &SphFluid2dGpu::SetFluidBounds>("fluidBounds").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetTimeScale, &SphFluid2dGpu::SetTimeScale>("timeScale").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetPhysicsTimeScale, &SphFluid2dGpu::SetPhysicsTimeScale>("physicsTimeScale").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetSolverType, &SphFluid2dGpu::SetSolverType>("solverType").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetParticleCount, &SphFluid2dGpu::SetParticleCount>("particleCount").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetInitialDistributionRadius, &SphFluid2dGpu::SetInitialDistributionRadius>("initialDistributionRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetInitialDistributionPosition, &SphFluid2dGpu::SetInitialDistributionPosition>("initialDistributionPosition").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetEffectRadius, &SphFluid2dGpu::SetEffectRadius>("effectRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetMass, &SphFluid2dGpu::SetMass>("mass").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetViscosity, &SphFluid2dGpu::SetViscosity>("viscosity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetSurfaceTension, &SphFluid2dGpu::SetSurfaceTension>("surfaceTension").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetCollisionDampening, &SphFluid2dGpu::SetCollisionDampening>("collisionDampening").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetTargetDensity, &SphFluid2dGpu::SetTargetDensity>("targetDensity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetPressureMultiplier, &SphFluid2dGpu::SetPressureMultiplier>("pressureMultiplier").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetNearPressureRatio, &SphFluid2dGpu::SetNearPressureRatio>("nearPressureRatio").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetMaxVelocity, &SphFluid2dGpu::SetMaxVelocity>("maxVelocity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetGravity, &SphFluid2dGpu::SetGravity>("gravity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorRadius, &SphFluid2dGpu::SetAttractorRadius>("attractorRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorStrength, &SphFluid2dGpu::SetAttractorStrength>("attractorStrength").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorState, &SphFluid2dGpu::SetAttractorState>("attractorState").Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorPoint, &SphFluid2dGpu::SetAttractorPoint>("attractorPoint").Inspectable()
			.Property<&SphFluid2dGpu::GetColorMode, &SphFluid2dGpu::SetColorMode>("colorMode").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetVisualRadius, &SphFluid2dGpu::SetVisualRadius>("visualRadius").Serializable().Inspectable()
			// Owned resources. Not serialized, as OnCreate() creates them. Registered so handles to them get redirected when copying:
			.Property<&SphFluid2dGpu::m_particleMesh>("particleMesh")
			.Property<&SphFluid2dGpu::m_ringMesh>("ringMesh")
			.Property<&SphFluid2dGpu::m_ringMaterial>("ringMaterial");

		Reflection::Register<SphFluid2dGpuSolver::SolverType>()
			.EnumValue<SphFluid2dGpuSolver::SolverType::leapFrog>("Leapfrog")
			.EnumValue<SphFluid2dGpuSolver::SolverType::velocityVerlet>("Velocity Verlet")
			.EnumValue<SphFluid2dGpuSolver::SolverType::rungeKutta2>("Runge-Kutta 2");
	}



	// Overrides:
	void SphFluid2dGpu::OnCreate()
	{
		m_particleMaterial = AssetManager::GetMaterial("particle2d");
		m_ringMaterial = AssetManager::GetMaterial<ForwardMaterial>("pbrForward")->CopyWithDefaultBindings("attractorRing");
		m_ringMaterial.SetValue("SurfaceProperties", "surface_isLit", false);
		m_ringMaterial.SetValue("SurfaceProperties", "surface_diffuseColor", Float4::red);
		UpdateParticleMesh();
		UpdateRingMesh();
		m_callProperties = CallProperties(m_particleMaterial);
		m_computeShaders.Init();
		Reset();
	}
	void SphFluid2dGpu::Start()
	{
		editorWindow = std::make_unique<emberEditor::SphFluid2dGpuEditorWindow>(this);
	}
	void SphFluid2dGpu::FixedUpdate()
	{
		if (m_reset)
		{
			DispatchReset();
			return;
		}
		if (!m_isRunning)
			return;
		m_tripleBufferState.PublishFinishedWrites();

		// Do multiple iterations of deltaT<=dt if timeScale is bigger 1. Otherwise 1 iteration per FixedUpdate().
		float dt = Time::GetFixedDeltaTime();
		float timeStep = m_timeScale * dt;
		float restTime = timeStep;
		uint32_t sourceDataIndex = m_tripleBufferState.GetSrcIndex();
		uint32_t destinationDataIndex = m_tripleBufferState.GetDstIndex();
		SphFluid2dGpuSolver::Settings simulationSettings = GetSimulationSettings();
		SphFluid2dGpuSolver::Attractor simulationAttractor = GetSimulationAttractor();
		while (restTime > 0.0f)
		{
			float deltaT = math::Min(dt, restTime);
			SphFluid2dGpuSolver::TimeStep(deltaT, simulationSettings, simulationAttractor, m_computeShaders, m_scratchData, m_tripleData, sourceDataIndex, destinationDataIndex);
			m_tripleBufferState.CommitWrite(Compute::Physics::GetActiveSessionID());
			sourceDataIndex = m_tripleBufferState.GetSrcIndex();
			destinationDataIndex = m_tripleBufferState.GetDstIndex();
			restTime -= deltaT;
		}
		m_timeStep++;
	}
	void SphFluid2dGpu::Update()
	{
		UpdateBenchmark();

		// Detect framerate crash:
		if (m_isRunning && m_benchmarkState != BenchmarkState::running && Time::GetDeltaTime() > 0.1f)
		{
			m_isRunning = false;
			LOG_TRACE("Stopped simulation due to framerate crash.");
		}

		// Keyboard interactions:
		if (!GetIsBenchmarking() && EventSystem::KeyDown(Input::Key::Space))
		{
			SetIsRunning(!m_isRunning);
			if (m_isRunning)
				LOG_TRACE("Simulation running.");
			else
				LOG_TRACE("Simulation stopped.");
		}
		if (!GetIsBenchmarking() && EventSystem::KeyDown(Input::Key::Delete))
		{
			Reset();
			LOG_TRACE("Simulation stopped and reset.");
		}

		// Reset:
		if (m_reset)
			return;

		m_tripleBufferState.PublishFinishedWrites();

		// Mouse scrolling:
		float mouseScroll = EventSystem::MouseScrollY();
		if (!GetIsBenchmarking() && mouseScroll != 0)
		{
			if (EventSystem::KeyDownOrHeld(Input::Key::ShiftLeft))
			{
				float zoomFactor = 1.0f + 0.1f * mouseScroll;
				SetAttractorStrength(zoomFactor * m_attractor.strength);
			}
			else
			{
				float zoomFactor = 1.0f + 0.1f * mouseScroll;
				SetAttractorRadius(zoomFactor * m_attractor.radius);
			}
		}

		// Mouse left and right click:
		Camera* pCamera = World::GetActiveCamera().Get();
		if (!GetIsBenchmarking() && pCamera != nullptr && (EventSystem::MouseHeld(Input::MouseButton::Left) ^ EventSystem::MouseHeld(Input::MouseButton::Right)))
		{
			Ray ray = pCamera->GetClickRay();
			RayHit hit = m_settings.fluidBounds.IntersectRay(ray);
			if (hit.GetHit())
			{
				SetAttractorPoint(Float2(hit.GetPoint()));
				Float4x4 localToWorldMatrix = Float4x4::TRS(hit.GetPoint(), Float3x3::identity, Float3(1.0f));
				DrawData drawData(localToWorldMatrix, m_ringMesh, m_ringMaterial, false, false);
				Renderer::DrawMesh(drawData);
				if (EventSystem::MouseHeld(Input::MouseButton::Left))
					SetAttractorState(1);
				if (EventSystem::MouseHeld(Input::MouseButton::Right))
					SetAttractorState(-1);
			}
			else
				SetAttractorState(0);
		}
		else
			SetAttractorState(0);

		// Rendering:
		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		Gizmo::SetDefaultState();
		Gizmo::DrawRotatedBounds(localToWorldMatrix, m_settings.fluidBounds, 0.01f);
		m_tripleBufferState.MarkRead();
		uint32_t readDataIndex = m_tripleBufferState.GetReadIndex();

		// Passes changed settings on to the particle draw call.
		if (m_gpuSettingsDirty)
		{
			m_callProperties.SetValue("Values", "targetDensity", m_settings.targetDensity);
			m_callProperties.SetValue("Values", "maxVelocity", m_physicsTimeScale * m_settings.maxVelocity);
			m_callProperties.SetValue("Values", "colorMode", m_colorMode);
			m_gpuSettingsDirty = false;
		}
		m_callProperties.SetBuffer("positionBuffer", m_tripleData.positionBuffer.GetBuffer(readDataIndex));
		m_callProperties.SetBuffer("velocityBuffer", m_tripleData.velocityBuffer.GetBuffer(readDataIndex));
		m_callProperties.SetBuffer("densityBuffer", m_tripleData.densityBuffer.GetBuffer(readDataIndex));
		m_callProperties.SetBuffer("normalBuffer", m_tripleData.normalBuffer.GetBuffer(readDataIndex));
		m_callProperties.SetBuffer("curvatureBuffer", m_tripleData.curvatureBuffer.GetBuffer(readDataIndex));
		DrawData drawData(localToWorldMatrix, m_particleMesh, m_particleMaterial, m_particleCount, InstanceBuffer(), false, false);
		Renderer::DrawMesh(drawData, m_callProperties);
	}



	// Setters:
    // Management:
	void SphFluid2dGpu::Reset()
	{
		if (m_benchmarkState != BenchmarkState::idle)
		{
			EndBenchmark();
			LOG_INFO("SPH 2D GPU benchmark cancelled by reset.");
		}
		m_reset = true;
	}
	void SphFluid2dGpu::SetIsRunning(bool isRunning)
	{
		if (!isRunning && GetIsBenchmarking())
		{
			EndBenchmark();
			LOG_INFO("SPH 2D GPU benchmark cancelled by stopping the simulation.");
		}
		m_isRunning = isRunning;
	}
	void SphFluid2dGpu::SetUseHashGridOptimization(bool useGridOptimization)
	{
		m_settings.useHashGridOptimization = useGridOptimization;
	}
	void SphFluid2dGpu::SetFluidBounds(const RotatedBounds& bounds)
	{
		if (m_settings.fluidBounds != bounds)
		{
			m_settings.fluidBounds = ToSimulationPlane(bounds);
			SetAttractorPoint(Float2(m_settings.fluidBounds.localBounds.center));
		}
	}
    // Time:
	void SphFluid2dGpu::SetTimeScale(float timeScale)
	{
		m_timeScale = timeScale;
	}
	void SphFluid2dGpu::SetPhysicsTimeScale(float physicsTimeScale)
	{
		physicsTimeScale = math::Max(1e-4f, physicsTimeScale);
		if (m_physicsTimeScale != physicsTimeScale)
		{
			m_physicsTimeScale = physicsTimeScale;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetSolverType(SphFluid2dGpuSolver::SolverType solverType)
	{
		switch (solverType)
		{
		case SphFluid2dGpuSolver::SolverType::leapFrog:
		case SphFluid2dGpuSolver::SolverType::velocityVerlet:
		case SphFluid2dGpuSolver::SolverType::rungeKutta2:
			m_settings.solverType = solverType;
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
    // Fluid:
	void SphFluid2dGpu::SetParticleCount(int particleCount)
	{
		particleCount = math::Max(1, particleCount);
		if (m_particleCount != particleCount)
		{
			m_particleCount = particleCount;
			m_reset = true;
		}
	}
	void SphFluid2dGpu::SetInitialDistributionRadius(float initialDistributionRadius)
	{
		initialDistributionRadius = math::Max(1e-4f, initialDistributionRadius);
		if (m_initialDistributionRadius != initialDistributionRadius)
		{
			m_initialDistributionRadius = initialDistributionRadius;
			m_reset = true;
		}
	}
	void SphFluid2dGpu::SetInitialDistributionPosition(const Float2& initialDistributionPosition)
	{
		if (m_initialDistributionPosition != initialDistributionPosition)
		{
			m_initialDistributionPosition = initialDistributionPosition;
			m_reset = true;
		}
	}
	void SphFluid2dGpu::SetEffectRadius(float effectRadius)
	{
		effectRadius = math::Max(1e-4f, effectRadius);
		m_settings.effectRadius = effectRadius;
	}
	void SphFluid2dGpu::SetMass(float mass)
	{
		mass = math::Max(1e-4f, mass);
		m_settings.mass = mass;
	}
	void SphFluid2dGpu::SetViscosity(float viscosity)
	{
		m_settings.viscosity = viscosity;
	}
	void SphFluid2dGpu::SetSurfaceTension(float surfaceTension)
	{
		m_settings.surfaceTension = surfaceTension;
	}
	void SphFluid2dGpu::SetCollisionDampening(float collisionDampening)
	{
		m_settings.collisionDampening = collisionDampening;
	}
	void SphFluid2dGpu::SetTargetDensity(float targetDensity)
	{
		targetDensity = math::Max(1e-4f, targetDensity);
		if (m_settings.targetDensity != targetDensity)
		{
			m_settings.targetDensity = targetDensity;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetPressureMultiplier(float pressureMultiplier)
	{
		m_settings.pressureMultiplier = pressureMultiplier;
	}
	void SphFluid2dGpu::SetNearPressureRatio(float nearPressureRatio)
	{
		nearPressureRatio = math::Max(0.0f, nearPressureRatio);
		m_settings.nearPressureRatio = nearPressureRatio;
	}
	void SphFluid2dGpu::SetMaxVelocity(float maxVelocity)
	{
		maxVelocity = math::Max(1e-4f, maxVelocity);
		if (m_settings.maxVelocity != maxVelocity)
		{
			m_settings.maxVelocity = maxVelocity;
			m_gpuSettingsDirty = true;
		}
	}
    // Forces:
	void SphFluid2dGpu::SetGravity(float gravity)
	{
		m_settings.gravity = gravity;
	}
	void SphFluid2dGpu::SetAttractorRadius(float attractorRadius)
	{
		attractorRadius = math::Max(1e-4f, attractorRadius);
		if (m_attractor.radius != attractorRadius)
		{
			m_attractor.radius = attractorRadius;
			if (!m_ringMesh.IsEmpty())
				UpdateRingMesh();
		}
	}
	void SphFluid2dGpu::SetAttractorStrength(float attractorStrength)
	{
		attractorStrength = math::Max(1e-4f, attractorStrength);
		m_attractor.strength = attractorStrength;
	}
	void SphFluid2dGpu::SetAttractorState(int attractorState)
	{
		m_attractor.state = attractorState;
	}
	void SphFluid2dGpu::SetAttractorPoint(const Float2& attractorPoint)
	{
		m_attractor.point = attractorPoint;
	}
	// Visuals:
	void SphFluid2dGpu::SetColorMode(int colorMode)
	{
		colorMode = math::Clamp(colorMode, 0, 3);
		if (m_colorMode != colorMode)
		{
			m_colorMode = colorMode;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetVisualRadius(float visualRadius)
	{
		visualRadius = math::Max(0.01f, visualRadius);
		if (m_visualRadius != visualRadius)
		{
			m_visualRadius = visualRadius;
			if (!m_particleMesh.IsEmpty())
				UpdateParticleMesh();
		}
	}



	// Getters:
    // Management:
	bool SphFluid2dGpu::GetIsRunning() const
	{
		return m_isRunning;
	}
	bool SphFluid2dGpu::GetUseGridOptimization() const
	{
		return m_settings.useHashGridOptimization;
	}
	RotatedBounds SphFluid2dGpu::GetFluidBounds() const
	{
		return m_settings.fluidBounds;
	}
	// Benchmark:
	bool SphFluid2dGpu::GetIsBenchmarking() const
	{
		return m_benchmarkState != BenchmarkState::idle;
	}
	double SphFluid2dGpu::GetBenchmarkRemainingTime() const
	{
		return std::max(0.0, benchmarkDuration - m_benchmarkElapsedTime);
	}
    // Time:
	float SphFluid2dGpu::GetTimeScale() const
	{
		return m_timeScale;
	}
	float SphFluid2dGpu::GetPhysicsTimeScale() const
	{
		return m_physicsTimeScale;
	}
	uint32_t SphFluid2dGpu::GetTimeStep() const
	{
		return m_timeStep;
	}
	SphFluid2dGpuSolver::SolverType SphFluid2dGpu::GetSolverType() const
	{
		return m_settings.solverType;
	}
    // Fluid:
	int SphFluid2dGpu::GetParticleCount() const
	{
		return m_particleCount;
	}
	float SphFluid2dGpu::GetInitialDistributionRadius() const
	{
		return m_initialDistributionRadius;
	}
	Float2 SphFluid2dGpu::GetInitialDistributionPosition() const
	{
		return m_initialDistributionPosition;
	}
	float SphFluid2dGpu::GetEffectRadius() const
	{
		return m_settings.effectRadius;
	}
	float SphFluid2dGpu::GetMass() const
	{
		return m_settings.mass;
	}
	float SphFluid2dGpu::GetViscosity() const
	{
		return m_settings.viscosity;
	}
	float SphFluid2dGpu::GetSurfaceTension() const
	{
		return m_settings.surfaceTension;
	}
	float SphFluid2dGpu::GetCollisionDampening() const
	{
		return m_settings.collisionDampening;
	}
	float SphFluid2dGpu::GetTargetDensity() const
	{
		return m_settings.targetDensity;
	}
	float SphFluid2dGpu::GetPressureMultiplier() const
	{
		return m_settings.pressureMultiplier;
	}
	float SphFluid2dGpu::GetNearPressureRatio() const
	{
		return m_settings.nearPressureRatio;
	}
	float SphFluid2dGpu::GetMaxVelocity() const
	{
		return m_settings.maxVelocity;
	}
    // Forces:
	float SphFluid2dGpu::GetGravity() const
	{
		return m_settings.gravity;
	}
	float SphFluid2dGpu::GetAttractorRadius() const
	{
		return m_attractor.radius;
	}
	float SphFluid2dGpu::GetAttractorStrength() const
	{
		return m_attractor.strength;
	}
    int SphFluid2dGpu::GetAttractorState() const
    {
        return m_attractor.state;
    }
    Float2 SphFluid2dGpu::GetAttractorPoint() const
    {
        return m_attractor.point;
    }
	// Visuals:
	int SphFluid2dGpu::GetColorMode() const
	{
		return m_colorMode;
	}
	float SphFluid2dGpu::GetVisualRadius() const
	{
		return m_visualRadius;
	}



	// Debugging:
	void SphFluid2dGpu::Benchmark()
	{
		// Always use same camera setup for consistency:
		Camera* pCamera = World::GetActiveCamera().Get();
		if (pCamera == nullptr)
		{
			LOG_WARN("Cannot benchmark SPH 2D GPU without an active camera.");
			return;
		}
		Reset();
		m_benchmarkCameraControllerWasEnabled = false;
		if (CameraController* pController = pCamera->GetComponent<CameraController>().Get())
		{
			m_benchmarkCameraControllerWasEnabled = pController->GetIsEnabled();
			pController->SetIsEnabled(false);
		}

		// Match the initial camera transform in Fluid2dGpuScene:
		pCamera->GetTransform()->SetWorldPosition(Float3(0.0f, 0.0f, 17.0f));
		pCamera->GetTransform()->SetWorldRotation(Float3x3::identity);

		// Set benchmark stats to 0:
		m_isRunning = false;
		SetAttractorState(0);
		m_benchmarkState = BenchmarkState::waitingForReset;
		m_benchmarkElapsedTime = 0.0;
		m_benchmarkMinFps = 0.0;
		m_benchmarkMaxFps = 0.0;
		m_benchmarkFrameCount = 0;
		LOG_INFO("SPH 2D GPU benchmark: waiting for the simulation reset.");
	}
	void SphFluid2dGpu::Print()
	{
		LOG_INFO("Printing:");
		SetIsRunning(false);

		std::vector<float> densities(m_particleCount);
		m_tripleData.densityBuffer.Download(m_tripleBufferState.GetSrcIndex(), densities);
		std::vector<Float2> positions(m_particleCount);
		m_tripleData.positionBuffer.Download(m_tripleBufferState.GetSrcIndex(), positions);
		std::vector<Float2> forceDensities(m_particleCount);
		m_scratchData.forceDensityBuffer.Download(forceDensities);

		for (int i = 0; i < m_particleCount; i++)
			LOG_TRACE("positions[{}] = {}, density[{}] = {}, forceDensity[{}] = {}", i, positions[i].ToString(), i, densities[i], i, forceDensities[i].ToString());
	}



	// Private Methods:
	// Benchmark:
	void SphFluid2dGpu::UpdateBenchmark()
	{
		if (m_benchmarkState == BenchmarkState::waitingForReset)
		{
			if (!m_reset)
			{
				m_isRunning = true;
				m_benchmarkState = BenchmarkState::running;
				LOG_INFO("SPH 2D GPU benchmark: measuring FPS for 10 seconds.");
			}
			// This frame's delta time includes reset work, so start sampling next frame.
			return;
		}
		if (m_benchmarkState != BenchmarkState::running)
			return;

		// Update benchmark:
		double frameTime = Time::GetDeltaTime();
		if (frameTime <= 0.0)
			return;
		double fps = Time::GetFps();
		m_benchmarkMinFps = m_benchmarkFrameCount == 0 ? fps : std::min(m_benchmarkMinFps, fps);
		m_benchmarkMaxFps = std::max(m_benchmarkMaxFps, fps);
		m_benchmarkElapsedTime += frameTime;
		m_benchmarkFrameCount++;

		// End benchmark:
		if (m_benchmarkElapsedTime >= benchmarkDuration)
		{
			m_isRunning = false;
			EndBenchmark();
			double averageFps = static_cast<double>(m_benchmarkFrameCount) / m_benchmarkElapsedTime;
			const char* solverName = "Unknown";
			switch (m_settings.solverType)
			{
			case SphFluid2dGpuSolver::SolverType::leapFrog:
				solverName = "LeapFrog";
				break;
			case SphFluid2dGpuSolver::SolverType::velocityVerlet:
				solverName = "VelocityVerlet";
				break;
			case SphFluid2dGpuSolver::SolverType::rungeKutta2:
				solverName = "RungeKutta2";
				break;
			}
			LOG_INFO("SPH 2D GPU benchmark ({}): {} particles, {:.3f} seconds, {} frames. FPS min: {:.2f}, max: {:.2f}, average: {:.2f}.", solverName, m_particleCount, m_benchmarkElapsedTime, m_benchmarkFrameCount, m_benchmarkMinFps, m_benchmarkMaxFps, averageFps);
		}
	}
	void SphFluid2dGpu::EndBenchmark()
	{
		if (!GetIsBenchmarking())
			return;
		m_benchmarkState = BenchmarkState::idle;
		if (Camera* pCamera = World::GetActiveCamera().Get())
		{
			if (CameraController* pController = pCamera->GetComponent<CameraController>().Get())
				pController->SetIsEnabled(m_benchmarkCameraControllerWasEnabled);
		}
	}

	// Simulation:
	RotatedBounds SphFluid2dGpu::ToSimulationPlane(const RotatedBounds& bounds)
	{
		// The simulation lives in the local xy-plane, so the bounds can only move in it and rotate around z.
		Float3 xAxis = bounds.GetRotation3x3() * Float3::right;
		Float3 center(bounds.localBounds.center.x, bounds.localBounds.center.y, 0.0f);
		return RotatedBounds(center, bounds.localBounds.extent, Float3x3::RotateZ(math::Atan2(xAxis.y, xAxis.x)));
	}
	SphFluid2dGpuSolver::Settings SphFluid2dGpu::GetSimulationSettings() const
	{
		SphFluid2dGpuSolver::Settings settings = m_settings;
		settings.viscosity *= m_physicsTimeScale;
		settings.surfaceTension *= m_physicsTimeScale * m_physicsTimeScale;
		settings.pressureMultiplier *= m_physicsTimeScale * m_physicsTimeScale;
		settings.gravity *= m_physicsTimeScale * m_physicsTimeScale;
		settings.maxVelocity *= m_physicsTimeScale;
		return settings;
	}
	SphFluid2dGpuSolver::Attractor SphFluid2dGpu::GetSimulationAttractor() const
	{
		SphFluid2dGpuSolver::Attractor attractor = m_attractor;
		attractor.strength *= m_physicsTimeScale * m_physicsTimeScale;
		return attractor;
	}

	// Reset and rendering:
	void SphFluid2dGpu::UpdateParticleMesh()
	{
		m_particleMesh = MeshGenerator::Quad().Scale(m_visualRadius);
	}
	void SphFluid2dGpu::UpdateRingMesh()
	{
		m_ringMesh = MeshGenerator::ArcFlatUv(m_attractor.radius - 0.1f, m_attractor.radius + 0.1f, Degrees(360.0f), 100, "attractorRing");
	}
	void SphFluid2dGpu::DispatchReset()
	{
		if (m_pendingResetSessionID != Compute::Physics::invalidPhysicsSessionID)
		{
			if (!Compute::Physics::IsFinished(m_pendingResetSessionID))
				return;
			m_pendingResetSessionID = Compute::Physics::invalidPhysicsSessionID;
			m_reset = false;
			return;
		}
		if (!Compute::Physics::IsFinished())
			return;

		LOG_INFO("reset");
		m_timeStep = 0;
		m_tripleBufferState.Reset();
		m_pendingResetSessionID = Compute::Physics::GetActiveSessionID();
		m_scratchData.Reallocate(m_particleCount);
		m_tripleData.Reallocate(m_particleCount);

		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(m_computeShaders.computeType, m_computeShaders.sessionID);
		// Reset all buffer slots:
		for (uint32_t i = 0; i < PhysicsTripleBufferState::bufferCount; i++)
		{
			SphFluid2dGpuSolver::ResetData(m_computeShaders, m_scratchData, m_tripleData, i, m_initialDistributionRadius, m_initialDistributionPosition);
			Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(m_computeShaders.computeType, m_computeShaders.sessionID);
		}
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(m_computeShaders.computeType, m_computeShaders.sessionID);

		m_isRunning = false;
	}
}