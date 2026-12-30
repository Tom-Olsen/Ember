#include "sphFluid2dCpu.h"
#include "logger.h"
#include "reflection.h"
#include "sphFluid2dCpuEditorWindow.h"
#include "world.h"
#include <algorithm>
#include <stdexcept>



namespace fluidDynamics
{
	// Public Methods:
	// Constructor/Destructor:
	SphFluid2dCpu::SphFluid2dCpu()
	{
		// Management:
		m_useHashGridOptimization = true;
		m_settings.fluidBounds = RotatedBounds(Float3::zero, Float3(16.0f, 9.0f, 0.01f));

		// Time:
		m_timeScale = 2.0f;
		m_physicsTimeScale = 1.0f;
		m_settings.solverType = SphFluid2dCpuSolver::SolverType::leapFrog;

		// Fluid:
		m_particleCount = 400;
		m_initialDistributionRadius = 6.0f;
		m_initialDistributionPosition = Float2::zero;
		m_settings.effectRadius = 0.5f;
		m_settings.mass = 1.0f;
		m_settings.viscosity = 0.5f;
		m_settings.surfaceTension = 0.07f;
		m_settings.collisionDampening = 0.95f;
		m_settings.targetDensity = 15.0f;
		m_settings.pressureMultiplier = 20.0f;
		m_settings.nearPressureRatio = 0.1f;
		m_settings.maxVelocity = 5.0f;

		// Forces:
		m_settings.gravity = 0.5f;
		m_attractor.radius = 3.0f;
		m_attractor.strength = 2.0f;
		m_attractor.state = 0;

		// Visuals:
		m_colorMode = 0;
		m_visualRadius = 0.16f;
	}
	SphFluid2dCpu::~SphFluid2dCpu()
	{
		EndBenchmark();
	}



	// Reflection callback:
	void SphFluid2dCpu::RegisterReflection()
	{
		if (Reflection::IsRegistered<SphFluid2dCpu>())
			return;

		Component::RegisterReflection();
		Reflection::Register<SphFluid2dCpu>()
			.Base<Component>()
			.Property<&SphFluid2dCpu::GetIsRunning, &SphFluid2dCpu::SetIsRunning>("isRunning").Inspectable()
			.Property<&SphFluid2dCpu::GetUseGridOptimization, &SphFluid2dCpu::SetUseHashGridOptimization>("useHashGridOptimization").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetFluidBounds, &SphFluid2dCpu::SetFluidBounds>("fluidBounds").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetTimeScale, &SphFluid2dCpu::SetTimeScale>("timeScale").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetPhysicsTimeScale, &SphFluid2dCpu::SetPhysicsTimeScale>("physicsTimeScale").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetSolverType, &SphFluid2dCpu::SetSolverType>("solverType").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetParticleCount, &SphFluid2dCpu::SetParticleCount>("particleCount").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetInitialDistributionRadius, &SphFluid2dCpu::SetInitialDistributionRadius>("initialDistributionRadius").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetInitialDistributionPosition, &SphFluid2dCpu::SetInitialDistributionPosition>("initialDistributionPosition").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetEffectRadius, &SphFluid2dCpu::SetEffectRadius>("effectRadius").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetMass, &SphFluid2dCpu::SetMass>("mass").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetViscosity, &SphFluid2dCpu::SetViscosity>("viscosity").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetSurfaceTension, &SphFluid2dCpu::SetSurfaceTension>("surfaceTension").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetCollisionDampening, &SphFluid2dCpu::SetCollisionDampening>("collisionDampening").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetTargetDensity, &SphFluid2dCpu::SetTargetDensity>("targetDensity").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetPressureMultiplier, &SphFluid2dCpu::SetPressureMultiplier>("pressureMultiplier").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetNearPressureRatio, &SphFluid2dCpu::SetNearPressureRatio>("nearPressureRatio").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetMaxVelocity, &SphFluid2dCpu::SetMaxVelocity>("maxVelocity").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetGravity, &SphFluid2dCpu::SetGravity>("gravity").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetAttractorRadius, &SphFluid2dCpu::SetAttractorRadius>("attractorRadius").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetAttractorStrength, &SphFluid2dCpu::SetAttractorStrength>("attractorStrength").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetAttractorState, &SphFluid2dCpu::SetAttractorState>("attractorState").Inspectable()
			.Property<&SphFluid2dCpu::GetAttractorPoint, &SphFluid2dCpu::SetAttractorPoint>("attractorPoint").Inspectable()
			.Property<&SphFluid2dCpu::GetColorMode, &SphFluid2dCpu::SetColorMode>("colorMode").Serializable().Inspectable()
			.Property<&SphFluid2dCpu::GetVisualRadius, &SphFluid2dCpu::SetVisualRadius>("visualRadius").Serializable().Inspectable()
			// Owned resources. Not serialized, as OnCreate() creates them. Registered so handles to them get redirected when copying:
			.Property<&SphFluid2dCpu::m_particleMesh>("particleMesh")
			.Property<&SphFluid2dCpu::m_ringMesh>("ringMesh")
			.Property<&SphFluid2dCpu::m_ringMaterial>("ringMaterial");

		Reflection::Register<SphFluid2dCpuSolver::SolverType>()
			.EnumValue<SphFluid2dCpuSolver::SolverType::leapFrog>("Leapfrog")
			.EnumValue<SphFluid2dCpuSolver::SolverType::velocityVerlet>("Velocity Verlet")
			.EnumValue<SphFluid2dCpuSolver::SolverType::rungeKutta2>("Runge-Kutta 2");
	}



	// Overrides:
	void SphFluid2dCpu::OnCreate()
	{
		m_particleMaterial = AssetManager::GetMaterial("particle2d");
		m_ringMaterial = AssetManager::GetMaterial<ForwardMaterial>("pbrForward")->CopyWithDefaultBindings("attractorRing");
		m_ringMaterial.SetValue("SurfaceProperties", "surface_isLit", false);
		m_ringMaterial.SetValue("SurfaceProperties", "surface_diffuseColor", Float4::red);
		UpdateParticleMesh();
		UpdateRingMesh();
		ResetSimulation();
	}
	void SphFluid2dCpu::Start()
	{
		editorWindow = std::make_unique<emberEditor::SphFluid2dCpuEditorWindow>(this);
	}
	void SphFluid2dCpu::FixedUpdate()
	{
		if (m_reset)
		{
			ResetSimulation();
			return;
		}
		if (!m_isRunning)
			return;

		// Do multiple iterations of deltaT<=dt if timeScale is bigger 1. Otherwise 1 iteration per FixedUpdate().
		float dt = Time::GetFixedDeltaTime();
		float timeStep = m_timeScale * dt;
		float restTime = timeStep;
		SphFluid2dCpuSolver::Settings simulationSettings = GetSimulationSettings();
		SphFluid2dCpuSolver::Attractor simulationAttractor = GetSimulationAttractor();
		while (restTime > 0.0f)
		{
			float deltaT = math::Min(dt, restTime);
			SphFluid2dCpuSolver::TimeStep(deltaT, simulationSettings, simulationAttractor, m_data, m_rungeKutta);
			restTime -= deltaT;
		}
		m_timeStep++;
	}
	void SphFluid2dCpu::Update()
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
		for (int i = 0; i < m_particleCount; i++)
		{
			Float4x4 particleLocalToWorld = localToWorldMatrix * Float4x4::Translate(Float3(m_data.positions[i], 0.0f));
			DrawData drawData(particleLocalToWorld, m_particleMesh, m_particleMaterial, false, false);
			CallProperties callProperties = Renderer::DrawMesh(drawData);

			// Color by density:
			if (m_colorMode == 0)
			{
				float t = (m_data.densities[i] - m_settings.targetDensity) / m_settings.targetDensity;
				float t0 = math::Clamp(t, 0.0f, 1.0f);
				float t1 = math::Clamp(t - 1.0f, 0.0f, 1.0f);
				Float4 colorA = t0 * Float4::white + (1.0f - t0) * Float4::blue;
				Float4 colorB = t1 * Float4::red + (1.0f - t1) * Float4::white;
				Float4 color = (t < 1.0f) ? colorA : colorB;
				callProperties.SetValue("SurfaceProperties", "surface_diffuseColor", color);
			}
			// Color by velocity:
			else if (m_colorMode == 1)
			{
				float t = m_data.velocities[i].Length() / (m_physicsTimeScale * m_settings.maxVelocity);
				float t0 = 2.0f * t;
				float t1 = math::Abs(2.0f * t - 1.0f);
				Float4 colorA = t0 * Float4::white + (1.0f - t0) * Float4::blue;
				Float4 colorB = t1 * Float4::red + (1.0f - t1) * Float4::white;
				Float4 color = (t < 0.5f) ? colorA : colorB;
				callProperties.SetValue("SurfaceProperties", "surface_diffuseColor", color);
			}
			// Color by normal:
			else if (m_colorMode == 2)
			{
				Float4 color = Float4(m_data.normals[i].x, m_data.normals[i].y, 0, 1);
				callProperties.SetValue("SurfaceProperties", "surface_diffuseColor", color);
			}
			// Color by curvature:
			else if (m_colorMode == 3)
			{
				Float4 color = (0.5f + m_data.curvatures[i]) * Float4(0, 0, 1, 1);
				callProperties.SetValue("SurfaceProperties", "surface_diffuseColor", color);
			}
		}
	}



	// Setters:
	// Management:
	void SphFluid2dCpu::Reset()
	{
		if (m_benchmarkState != BenchmarkState::idle)
		{
			EndBenchmark();
			LOG_INFO("SPH 2D CPU benchmark cancelled by reset.");
		}
		m_reset = true;
	}
	void SphFluid2dCpu::SetIsRunning(bool isRunning)
	{
		if (!isRunning && GetIsBenchmarking())
		{
			EndBenchmark();
			LOG_INFO("SPH 2D CPU benchmark cancelled by stopping the simulation.");
		}
		m_isRunning = isRunning;
	}
	void SphFluid2dCpu::SetUseHashGridOptimization(bool useGridOptimization)
	{
		m_useHashGridOptimization = useGridOptimization;
	}
	void SphFluid2dCpu::SetFluidBounds(const RotatedBounds& bounds)
	{
		if (m_settings.fluidBounds != bounds)
		{
			m_settings.fluidBounds = ToSimulationPlane(bounds);
			SetAttractorPoint(Float2(m_settings.fluidBounds.localBounds.center));
		}
	}
	// Time:
	void SphFluid2dCpu::SetTimeScale(float timeScale)
	{
		m_timeScale = timeScale;
	}
	void SphFluid2dCpu::SetPhysicsTimeScale(float physicsTimeScale)
	{
		physicsTimeScale = math::Max(1e-4f, physicsTimeScale);
		m_physicsTimeScale = physicsTimeScale;
	}
	void SphFluid2dCpu::SetSolverType(SphFluid2dCpuSolver::SolverType solverType)
	{
		switch (solverType)
		{
		case SphFluid2dCpuSolver::SolverType::leapFrog:
		case SphFluid2dCpuSolver::SolverType::velocityVerlet:
		case SphFluid2dCpuSolver::SolverType::rungeKutta2:
			m_settings.solverType = solverType;
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
	// Fluid:
	void SphFluid2dCpu::SetParticleCount(int particleCount)
	{
		particleCount = math::Max(1, particleCount);
		if (m_particleCount != particleCount)
		{
			m_particleCount = particleCount;
			m_reset = true;
		}
	}
	void SphFluid2dCpu::SetInitialDistributionRadius(float initialDistributionRadius)
	{
		initialDistributionRadius = math::Max(1e-4f, initialDistributionRadius);
		if (m_initialDistributionRadius != initialDistributionRadius)
		{
			m_initialDistributionRadius = initialDistributionRadius;
			m_reset = true;
		}
	}
	void SphFluid2dCpu::SetInitialDistributionPosition(const Float2& initialDistributionPosition)
	{
		if (m_initialDistributionPosition != initialDistributionPosition)
		{
			m_initialDistributionPosition = initialDistributionPosition;
			m_reset = true;
		}
	}
	void SphFluid2dCpu::SetEffectRadius(float effectRadius)
	{
		effectRadius = math::Max(1e-4f, effectRadius);
		m_settings.effectRadius = effectRadius;
	}
	void SphFluid2dCpu::SetMass(float mass)
	{
		mass = math::Max(1e-4f, mass);
		m_settings.mass = mass;
	}
	void SphFluid2dCpu::SetViscosity(float viscosity)
	{
		m_settings.viscosity = viscosity;
	}
	void SphFluid2dCpu::SetSurfaceTension(float surfaceTension)
	{
		m_settings.surfaceTension = surfaceTension;
	}
	void SphFluid2dCpu::SetCollisionDampening(float collisionDampening)
	{
		m_settings.collisionDampening = collisionDampening;
	}
	void SphFluid2dCpu::SetTargetDensity(float targetDensity)
	{
		targetDensity = math::Max(1e-4f, targetDensity);
		m_settings.targetDensity = targetDensity;
	}
	void SphFluid2dCpu::SetPressureMultiplier(float pressureMultiplier)
	{
		m_settings.pressureMultiplier = pressureMultiplier;
	}
	void SphFluid2dCpu::SetNearPressureRatio(float nearPressureRatio)
	{
		nearPressureRatio = math::Max(0.0f, nearPressureRatio);
		m_settings.nearPressureRatio = nearPressureRatio;
	}
	void SphFluid2dCpu::SetMaxVelocity(float maxVelocity)
	{
		maxVelocity = math::Max(1e-4f, maxVelocity);
		m_settings.maxVelocity = maxVelocity;
	}
	// Forces:
	void SphFluid2dCpu::SetGravity(float gravity)
	{
		m_settings.gravity = gravity;
	}
	void SphFluid2dCpu::SetAttractorRadius(float attractorRadius)
	{
		attractorRadius = math::Max(1e-4f, attractorRadius);
		if (m_attractor.radius != attractorRadius)
		{
			m_attractor.radius = attractorRadius;
			if (!m_ringMesh.IsEmpty())
				UpdateRingMesh();
		}
	}
	void SphFluid2dCpu::SetAttractorStrength(float attractorStrength)
	{
		attractorStrength = math::Max(1e-4f, attractorStrength);
		m_attractor.strength = attractorStrength;
	}
	void SphFluid2dCpu::SetAttractorState(int attractorState)
	{
		m_attractor.state = attractorState;
	}
	void SphFluid2dCpu::SetAttractorPoint(const Float2& attractorPoint)
	{
		m_attractor.point = attractorPoint;
	}
	// Visuals:
	void SphFluid2dCpu::SetColorMode(int colorMode)
	{
		colorMode = math::Clamp(colorMode, 0, 3);
		m_colorMode = colorMode;
	}
	void SphFluid2dCpu::SetVisualRadius(float visualRadius)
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
	bool SphFluid2dCpu::GetIsRunning() const
	{
		return m_isRunning;
	}
	bool SphFluid2dCpu::GetUseGridOptimization() const
	{
		return m_useHashGridOptimization;
	}
	RotatedBounds SphFluid2dCpu::GetFluidBounds() const
	{
		return m_settings.fluidBounds;
	}
	// Benchmark:
	bool SphFluid2dCpu::GetIsBenchmarking() const
	{
		return m_benchmarkState != BenchmarkState::idle;
	}
	double SphFluid2dCpu::GetBenchmarkRemainingTime() const
	{
		return std::max(0.0, benchmarkDuration - m_benchmarkElapsedTime);
	}
	// Time:
	float SphFluid2dCpu::GetTimeScale() const
	{
		return m_timeScale;
	}
	float SphFluid2dCpu::GetPhysicsTimeScale() const
	{
		return m_physicsTimeScale;
	}
	uint32_t SphFluid2dCpu::GetTimeStep() const
	{
		return m_timeStep;
	}
	SphFluid2dCpuSolver::SolverType SphFluid2dCpu::GetSolverType() const
	{
		return m_settings.solverType;
	}
	// Fluid:
	int SphFluid2dCpu::GetParticleCount() const
	{
		return m_particleCount;
	}
	float SphFluid2dCpu::GetInitialDistributionRadius() const
	{
		return m_initialDistributionRadius;
	}
	Float2 SphFluid2dCpu::GetInitialDistributionPosition() const
	{
		return m_initialDistributionPosition;
	}
	float SphFluid2dCpu::GetEffectRadius() const
	{
		return m_settings.effectRadius;
	}
	float SphFluid2dCpu::GetMass() const
	{
		return m_settings.mass;
	}
	float SphFluid2dCpu::GetViscosity() const
	{
		return m_settings.viscosity;
	}
	float SphFluid2dCpu::GetSurfaceTension() const
	{
		return m_settings.surfaceTension;
	}
	float SphFluid2dCpu::GetCollisionDampening() const
	{
		return m_settings.collisionDampening;
	}
	float SphFluid2dCpu::GetTargetDensity() const
	{
		return m_settings.targetDensity;
	}
	float SphFluid2dCpu::GetPressureMultiplier() const
	{
		return m_settings.pressureMultiplier;
	}
	float SphFluid2dCpu::GetNearPressureRatio() const
	{
		return m_settings.nearPressureRatio;
	}
	float SphFluid2dCpu::GetMaxVelocity() const
	{
		return m_settings.maxVelocity;
	}
	// Forces:
	float SphFluid2dCpu::GetGravity() const
	{
		return m_settings.gravity;
	}
	float SphFluid2dCpu::GetAttractorRadius() const
	{
		return m_attractor.radius;
	}
	float SphFluid2dCpu::GetAttractorStrength() const
	{
		return m_attractor.strength;
	}
	int SphFluid2dCpu::GetAttractorState() const
	{
		return m_attractor.state;
	}
	Float2 SphFluid2dCpu::GetAttractorPoint() const
	{
		return m_attractor.point;
	}
	// Visuals:
	int SphFluid2dCpu::GetColorMode() const
	{
		return m_colorMode;
	}
	float SphFluid2dCpu::GetVisualRadius() const
	{
		return m_visualRadius;
	}



	// Debugging:
	void SphFluid2dCpu::Benchmark()
	{
		// Always use same camera setup for consistency:
		Camera* pCamera = World::GetActiveCamera().Get();
		if (pCamera == nullptr)
		{
			LOG_WARN("Cannot benchmark SPH 2D CPU without an active camera.");
			return;
		}
		Reset();
		m_benchmarkCameraControllerWasEnabled = false;
		if (CameraController* pController = pCamera->GetComponent<CameraController>().Get())
		{
			m_benchmarkCameraControllerWasEnabled = pController->GetIsEnabled();
			pController->SetIsEnabled(false);
		}

		// Match the initial camera transform in Fluid2dCpuScene:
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
		LOG_INFO("SPH 2D CPU benchmark: waiting for the simulation reset.");
	}
	void SphFluid2dCpu::Print()
	{
		LOG_INFO("Printing:");
		SetIsRunning(false);

		for (int i = 0; i < m_particleCount; i++)
			LOG_TRACE("positions[{}] = {}, density[{}] = {}, forceDensity[{}] = {}", i, m_data.positions[i].ToString(), i, m_data.densities[i], i, m_data.forceDensities[i].ToString());
	}



	// Private Methods:
	// Benchmark:
	void SphFluid2dCpu::UpdateBenchmark()
	{
		if (m_benchmarkState == BenchmarkState::waitingForReset)
		{
			if (!m_reset)
			{
				m_isRunning = true;
				m_benchmarkState = BenchmarkState::running;
				LOG_INFO("SPH 2D CPU benchmark: measuring FPS for 10 seconds.");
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
			case SphFluid2dCpuSolver::SolverType::leapFrog:
				solverName = "LeapFrog";
				break;
			case SphFluid2dCpuSolver::SolverType::velocityVerlet:
				solverName = "VelocityVerlet";
				break;
			case SphFluid2dCpuSolver::SolverType::rungeKutta2:
				solverName = "RungeKutta2";
				break;
			}
			LOG_INFO("SPH 2D CPU benchmark ({}): {} particles, {:.3f} seconds, {} frames. FPS min: {:.2f}, max: {:.2f}, average: {:.2f}.", solverName, m_particleCount, m_benchmarkElapsedTime, m_benchmarkFrameCount, m_benchmarkMinFps, m_benchmarkMaxFps, averageFps);
		}
	}
	void SphFluid2dCpu::EndBenchmark()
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
	RotatedBounds SphFluid2dCpu::ToSimulationPlane(const RotatedBounds& bounds)
	{
		// The simulation lives in the local xy-plane, so the bounds can only move in it and rotate around z.
		Float3 xAxis = bounds.GetRotation3x3() * Float3::right;
		Float3 center(bounds.localBounds.center.x, bounds.localBounds.center.y, 0.0f);
		return RotatedBounds(center, bounds.localBounds.extent, Float3x3::RotateZ(math::Atan2(xAxis.y, xAxis.x)));
	}
	SphFluid2dCpuSolver::Settings SphFluid2dCpu::GetSimulationSettings()
	{
		SphFluid2dCpuSolver::Settings settings = m_settings;
		settings.pHashGrid = m_useHashGridOptimization ? &m_hashGrid : nullptr;
		settings.viscosity *= m_physicsTimeScale;
		settings.surfaceTension *= m_physicsTimeScale * m_physicsTimeScale;
		settings.pressureMultiplier *= m_physicsTimeScale * m_physicsTimeScale;
		settings.gravity *= m_physicsTimeScale * m_physicsTimeScale;
		settings.maxVelocity *= m_physicsTimeScale;
		return settings;
	}
	SphFluid2dCpuSolver::Attractor SphFluid2dCpu::GetSimulationAttractor() const
	{
		SphFluid2dCpuSolver::Attractor attractor = m_attractor;
		attractor.strength *= m_physicsTimeScale * m_physicsTimeScale;
		return attractor;
	}

	// Reset and rendering:
	void SphFluid2dCpu::UpdateParticleMesh()
	{
		m_particleMesh = MeshGenerator::Quad().Scale(m_visualRadius);
	}
	void SphFluid2dCpu::UpdateRingMesh()
	{
		m_ringMesh = MeshGenerator::ArcFlatUv(m_attractor.radius - 0.1f, m_attractor.radius + 0.1f, Degrees(360.0f), 100, "attractorRing");
	}
	void SphFluid2dCpu::ResetSimulation()
	{
		LOG_INFO("reset");
		m_timeStep = 0;
		m_data.Reallocate(m_particleCount);
		m_rungeKutta.Reallocate(m_particleCount);
		m_hashGrid.Reallocate(m_particleCount);
		SphFluid2dCpuSolver::ResetData(m_data, m_initialDistributionRadius, m_initialDistributionPosition);

		// Fields for rendering the initial state:
		SphFluid2dCpuSolver::Settings settings = GetSimulationSettings();
		settings.pHashGrid = nullptr;
		SphFluid2dCpuSolver::ComputeDensities(settings, m_data.densities, m_data.nearDensities, m_data.positions);
		SphFluid2dCpuSolver::ComputeNormals(settings, m_data.normals, m_data.positions, m_data.densities);
		SphFluid2dCpuSolver::ComputeCurvatures(settings, m_data.curvatures, m_data.positions, m_data.densities, m_data.normals);

		m_isRunning = false;
		m_reset = false;
	}
}