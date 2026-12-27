#include "sphFluid3dGpu.h"
#include "logger.h"
#include "reflection.h"
#include "sphFluid3dGpuEditorWindow.h"
#include "world.h"
#include <algorithm>
#include <stdexcept>



namespace fluidDynamics
{
	// Public Methods:
	// Constructor/Destructor:
	SphFluid3dGpu::SphFluid3dGpu()
	{
		// Management:
		m_settings.useHashGridOptimization = true;
		m_settings.fluidBounds = RotatedBounds(Float3::zero, Float3(16.0f, 12.0f, 10.0f));

		// Time:
		m_timeScale = 1.0f;
		m_physicsTimeScale = 1.1f;
		m_settings.solverType = SphFluid3dGpuSolver::SolverType::leapFrog;

		// Fluid:
		m_particleCount = 100000;
		m_initialDistributionRadius = 9.0f;
		m_initialDistributionPosition = Float3::zero;
		m_settings.effectRadius = 1.0f;
		m_settings.mass = 1.0f;
		m_settings.viscosity = 2.0f;
		m_settings.surfaceTension = 0.5f;
		m_settings.collisionDampening = 0.95f;
		m_settings.targetDensity = 12.5f;
		m_settings.pressureMultiplier = 300.0f;
		m_settings.nearPressureRatio = 0.01f;
		m_settings.maxVelocity = 30.0f;

		// Forces:
		m_settings.gravity = 9.81f;
		m_attractor.radius = 6.0f;
		m_attractor.strength = 10.0f;
		m_attractor.state = 0;

		// Visuals:
		m_renderMode = RenderMode::water;

		// Particles:
		m_colorMode = 0;
		m_visualRadius = 0.2f;

		// Cloud:
		m_volumetricDensityResolution = Uint3(160, 120, 100);
		m_volumetricDensityRayStepLength = 0.4f;
		m_volumetricDensityAbsorption = 0.0001f;
		m_volumetricScattering = Float3(0.02f, 0.035f, 0.06f);
		m_volumetricLightMultiplier = 4.0f;
		m_renderVolumetricLight = true;
		m_volumetricLightingResolution = Uint3(120);

		// Water:
		m_waterSurfaceDensity = 10.0f;
		m_waterIndexOfRefraction = 1.333f;
		m_waterAbsorption = Float3(0.08f, 0.04f, 0.01f);
		m_waterStepCount = 128;
		m_waterRefinementStepCount = 8;
		m_waterStepLength = 0.5f;
		m_waterSurfaceInteractions = 4;
	}
	SphFluid3dGpu::~SphFluid3dGpu()
	{
		EndBenchmark();
	}



	// Reflection callback:
	void SphFluid3dGpu::RegisterReflection()
	{
		if (Reflection::IsRegistered<SphFluid3dGpu>())
			return;

		Component::RegisterReflection();
		Reflection::Register<SphFluid3dGpu>()
			.Base<Component>()
			.Property<&SphFluid3dGpu::m_environmentMap>("environmentMap").Serializable()
			.Property<&SphFluid3dGpu::GetIsRunning, &SphFluid3dGpu::SetIsRunning>("isRunning").Inspectable()
			.Property<&SphFluid3dGpu::GetUseGridOptimization, &SphFluid3dGpu::SetUseHashGridOptimization>("useHashGridOptimization").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetFluidBounds, &SphFluid3dGpu::SetFluidBounds>("fluidBounds").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetTimeScale, &SphFluid3dGpu::SetTimeScale>("timeScale").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetPhysicsTimeScale, &SphFluid3dGpu::SetPhysicsTimeScale>("physicsTimeScale").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetSolverType, &SphFluid3dGpu::SetSolverType>("solverType").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetParticleCount, &SphFluid3dGpu::SetParticleCount>("particleCount").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetInitialDistributionRadius, &SphFluid3dGpu::SetInitialDistributionRadius>("initialDistributionRadius").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetInitialDistributionPosition, &SphFluid3dGpu::SetInitialDistributionPosition>("initialDistributionPosition").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetEffectRadius, &SphFluid3dGpu::SetEffectRadius>("effectRadius").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetMass, &SphFluid3dGpu::SetMass>("mass").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetViscosity, &SphFluid3dGpu::SetViscosity>("viscosity").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetSurfaceTension, &SphFluid3dGpu::SetSurfaceTension>("surfaceTension").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetCollisionDampening, &SphFluid3dGpu::SetCollisionDampening>("collisionDampening").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetTargetDensity, &SphFluid3dGpu::SetTargetDensity>("targetDensity").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetPressureMultiplier, &SphFluid3dGpu::SetPressureMultiplier>("pressureMultiplier").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetNearPressureRatio, &SphFluid3dGpu::SetNearPressureRatio>("nearPressureRatio").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetMaxVelocity, &SphFluid3dGpu::SetMaxVelocity>("maxVelocity").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetGravity, &SphFluid3dGpu::SetGravity>("gravity").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetAttractorRadius, &SphFluid3dGpu::SetAttractorRadius>("attractorRadius").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetAttractorStrength, &SphFluid3dGpu::SetAttractorStrength>("attractorStrength").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetAttractorState, &SphFluid3dGpu::SetAttractorState>("attractorState").Inspectable()
			.Property<&SphFluid3dGpu::GetAttractorPoint, &SphFluid3dGpu::SetAttractorPoint>("attractorPoint").Inspectable()
			.Property<&SphFluid3dGpu::GetRenderMode, &SphFluid3dGpu::SetRenderMode>("renderMode").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetColorMode, &SphFluid3dGpu::SetColorMode>("colorMode").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVisualRadius, &SphFluid3dGpu::SetVisualRadius>("visualRadius").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricDensityResolution, &SphFluid3dGpu::SetVolumetricDensityResolution>("volumetricDensityResolution").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricDensityRayStepLength, &SphFluid3dGpu::SetVolumetricDensityRayStepLength>("volumetricDensityRayStepLength").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricDensityAbsorption, &SphFluid3dGpu::SetVolumetricDensityAbsorption>("volumetricDensityAbsorption").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricScattering, &SphFluid3dGpu::SetVolumetricScattering>("volumetricScattering").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricLightMultiplier, &SphFluid3dGpu::SetVolumetricLightMultiplier>("volumetricLightMultiplier").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetRenderVolumetricLight, &SphFluid3dGpu::SetRenderVolumetricLight>("renderVolumetricLight").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetVolumetricLightingResolution, &SphFluid3dGpu::SetVolumetricLightingResolution>("volumetricLightingResolution").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterSurfaceDensity, &SphFluid3dGpu::SetWaterSurfaceDensity>("waterSurfaceDensity").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterIndexOfRefraction, &SphFluid3dGpu::SetWaterIndexOfRefraction>("waterIndexOfRefraction").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterAbsorption, &SphFluid3dGpu::SetWaterAbsorption>("waterAbsorption").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterStepCount, &SphFluid3dGpu::SetWaterStepCount>("waterStepCount").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterRefinementStepCount, &SphFluid3dGpu::SetWaterRefinementStepCount>("waterRefinementStepCount").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterStepLength, &SphFluid3dGpu::SetWaterStepLength>("waterStepLength").Serializable().Inspectable()
			.Property<&SphFluid3dGpu::GetWaterSurfaceInteractions, &SphFluid3dGpu::SetWaterSurfaceInteractions>("waterSurfaceInteractions").Serializable().Inspectable()
			// Owned resources. Not serialized, as OnCreate() creates them. Registered so handles to them get redirected when copying:
			.Property<&SphFluid3dGpu::m_particleMesh>("particleMesh")
			.Property<&SphFluid3dGpu::m_attractorSphereMesh>("attractorSphereMesh")
			.Property<&SphFluid3dGpu::m_volumetricDensityCube>("volumetricDensityCube");

		Reflection::Register<SphFluid3dGpuSolver::SolverType>()
			.EnumValue<SphFluid3dGpuSolver::SolverType::leapFrog>("Leapfrog")
			.EnumValue<SphFluid3dGpuSolver::SolverType::velocityVerlet>("Velocity Verlet")
			.EnumValue<SphFluid3dGpuSolver::SolverType::rungeKutta2>("Runge-Kutta 2");
		Reflection::Register<RenderMode>()
			.EnumValue<RenderMode::particles>("Particles")
			.EnumValue<RenderMode::cloud>("Cloud")
			.EnumValue<RenderMode::water>("Water");
	}



	// Overrides:
	void SphFluid3dGpu::OnCreate()
	{
		if (!m_environmentMap.IsValid())
			m_environmentMap = AssetManager::GetTexture("skybox0");
		m_computeShaders.Init();
		m_waterComputeShader = AssetManager::GetComputeShader("water");
		m_particleMaterial = AssetManager::GetMaterial<ForwardMaterial>("particle3d");
		m_volumeRaycastMaterial = AssetManager::GetMaterial<ForwardMaterial>("volumeRaycast");
		m_transparentMaterial = AssetManager::GetMaterial<ForwardMaterial>("transparentMaterial");
		m_callProperties = CallProperties(m_particleMaterial);
		m_particleMesh = MeshGenerator::Quad();
		m_volumetricDensityCube = MeshGenerator::Cube();
		UpdateAttractorSphereMesh();
		Reset();
	}
	void SphFluid3dGpu::Start()
	{
		editorWindow = std::make_unique<emberEditor::SphFluid3dGpuEditorWindow>(this);
	}
	void SphFluid3dGpu::FixedUpdate()
	{
		ApplyGpuSettings();
		if (m_reset)
		{
			DispatchReset();
			return;
		}
		if (m_pendingVolumetricDensityResolutionChange || m_pendingVolumetricLightingResolutionChange)
		{
			Compute::Physics::WaitForFinish();
			if (m_pendingVolumetricDensityResolutionChange)
				m_tripleData.ReallocateDensityTexture3d(m_volumetricDensityResolution);
			if (m_pendingVolumetricLightingResolutionChange)
				m_tripleData.ReallocateOpticalDepthTexture3d(m_volumetricLightingResolution);
			m_pendingVolumetricDensityResolutionChange = false;
			m_pendingVolumetricLightingResolutionChange = false;
			m_pendingRenderRefresh = true;
		}
		if (!m_isRunning)
			return;
		m_computeShaders.SetAttractorState(m_attractor.state);
		m_computeShaders.SetAttractorPoint(m_attractor.point);
		m_tripleBufferState.PublishFinishedWrites();

		// Do multiple iterations of deltaT<=dt if timeScale is bigger 1. Otherwise 1 iteration per FixedUpdate().
		float dt = Time::GetFixedDeltaTime();
		float timeStep = m_timeScale * dt;
		float restTime = timeStep;
		uint32_t sourceDataIndex = m_tripleBufferState.GetSrcIndex();
		uint32_t destinationDataIndex = m_tripleBufferState.GetDstIndex();
		bool physicsDataWritten = false;
		while (restTime > 0.0f)
		{
			float deltaT = math::Min(dt, restTime);
			SphFluid3dGpuSolver::TimeStep(deltaT, m_settings, m_computeShaders, m_scratchData, m_tripleData, sourceDataIndex, destinationDataIndex);
			m_tripleBufferState.CommitWrite(Compute::Physics::GetActiveSessionID());
			physicsDataWritten = true;
			sourceDataIndex = m_tripleBufferState.GetSrcIndex();
			destinationDataIndex = m_tripleBufferState.GetDstIndex();
			restTime -= deltaT;
		}
		m_timeStep++;

		// Refresh volume textures for the newly written particle state:
		if (physicsDataWritten && (m_renderMode == RenderMode::cloud || m_renderMode == RenderMode::water))
		{
			DispatchVolumetricRenderData(m_computeShaders, sourceDataIndex);
			m_pendingRenderRefresh = false;
		}
	}
	void SphFluid3dGpu::Update()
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
		ApplyGpuSettings();
		m_tripleBufferState.PublishFinishedWrites();

		// Light color and intensity are read by the shader each frame; optical depth caches the light bounds.
		if (!m_isRunning && m_renderMode == RenderMode::cloud && m_renderVolumetricLight)
		{
			uint32_t readDataIndex = m_tripleBufferState.GetReadIndex();
			RotatedBounds lightBounds;
			bool hasDirectionalLight = TryGetDirectionalLightBounds(lightBounds);
			if (hasDirectionalLight != m_tripleData.hasOpticalDepthTexture3d[readDataIndex]
				|| (hasDirectionalLight && lightBounds != m_tripleData.opticalDepthBounds[readDataIndex]))
				m_pendingRenderRefresh = true;
		}
		if (m_pendingRenderRefresh)
			RefreshRenderData();

		// Mouse scrolling:
		float mouseScroll = EventSystem::MouseScrollY();
		if (!GetIsBenchmarking() && mouseScroll != 0)
		{
			if (EventSystem::KeyDownOrHeld(Input::Key::ShiftLeft))
			{
				float zoomFactor = 1.0f + 0.1f * mouseScroll;
				SetAttractorStrength(zoomFactor * m_attractor.strength);
			}
			if (EventSystem::KeyDownOrHeld(Input::Key::CtrlLeft))
			{
				float zoomFactor = 1.0f + 0.1f * mouseScroll;
				SetAttractorRadius(zoomFactor * m_attractor.radius);
			}
		}

		// Keyboard attractor activation:
		if (!GetIsBenchmarking())
		{
			int attractorState = (int)EventSystem::KeyDownOrHeld(Input::Key::Num1) - (int)EventSystem::KeyDownOrHeld(Input::Key::Num2);
			SetAttractorState(attractorState);
		}

		// Rendering:
		Float4x4 localToWorld = GetTransform()->GetLocalToWorldMatrix();
		Gizmo::SetDefaultState();
		//Gizmo::DrawRotatedBounds(localToWorld, m_settings.fluidBounds, 0.2f);
		if (m_attractor.state != 0)
		{
			Float4x4 attractorLocalToWorld = localToWorld * Float4x4::Translate(m_attractor.point);
			DrawData drawData(attractorLocalToWorld, m_attractorSphereMesh, m_transparentMaterial, false, false);
			CallProperties callProperties = Renderer::DrawMesh(drawData);
			callProperties.SetValue("SurfaceProperties", "surface_diffuseColor", Float4(1.0f, 0.0f, 0.0f, 0.25f));
		}
		m_tripleBufferState.MarkRead();
		m_lastRenderFrameIndex = Renderer::GetFrameIndex();
		uint32_t readDataIndex = m_tripleBufferState.GetReadIndex();
		switch (m_renderMode)
		{
			case RenderMode::particles:
			{
				m_particleMaterial->SetBuffer("positionBuffer", m_tripleData.positionBuffer.GetBuffer(readDataIndex));
				m_particleMaterial->SetBuffer("velocityBuffer", m_tripleData.velocityBuffer.GetBuffer(readDataIndex));
				m_particleMaterial->SetBuffer("densityBuffer", m_tripleData.densityBuffer.GetBuffer(readDataIndex));
				m_particleMaterial->SetBuffer("normalBuffer", m_tripleData.normalBuffer.GetBuffer(readDataIndex));
				m_particleMaterial->SetBuffer("curvatureBuffer", m_tripleData.curvatureBuffer.GetBuffer(readDataIndex));
				ShadowMaterial shadowMaterial = m_particleMaterial->GetShadowMaterial();
				if (shadowMaterial.IsValid())
					shadowMaterial->SetBuffer("positionBuffer", m_tripleData.positionBuffer.GetBuffer(readDataIndex));
				DrawData drawData(localToWorld, m_particleMesh, m_particleMaterial, m_particleCount, InstanceBuffer(), true, true);
				Renderer::DrawMesh(drawData, m_callProperties);
				break;
			}
			case RenderMode::cloud:
			{
				const RotatedBounds& fluidBounds = m_tripleData.fluidBounds[readDataIndex];

            	// Compute fluid to light matrix:
				Float4x4 fluidToLightMatrix = Float4x4::identity;
            	bool renderVolumetricLight = m_renderVolumetricLight && m_tripleData.hasOpticalDepthTexture3d[readDataIndex];
				if (renderVolumetricLight)
				{
					const RotatedBounds& lightBounds = m_tripleData.opticalDepthBounds[readDataIndex];
					Float3 fluidSize = fluidBounds.localBounds.GetSize();
					Float3 lightSize = lightBounds.localBounds.GetSize();
					Float4x4 fluidToSimulationMatrix = Float4x4::Translate(fluidBounds.localBounds.center)
						* fluidBounds.GetRotation4x4()
						* Float4x4::Scale(fluidSize)
						* Float4x4::Translate(Float3(-0.5f));
					Float4x4 simulationToLightMatrix = Float4x4::Translate(Float3(0.5f))
						* Float4x4::Scale(Float3::one / lightSize)
						* lightBounds.GetRotation4x4().Inverse()
						* Float4x4::Translate(-lightBounds.localBounds.center);
					fluidToLightMatrix = simulationToLightMatrix * fluidToSimulationMatrix;
				}

            	// Set shader values and bind textures:
				m_volumeRaycastMaterial->SetValue("Values", "fluidSize", fluidBounds.localBounds.GetSize());
				m_volumeRaycastMaterial->SetValue("Values", "absorption", m_volumetricDensityAbsorption);
				m_volumeRaycastMaterial->SetValue("Values", "fluidToLightMatrix", fluidToLightMatrix);
				m_volumeRaycastMaterial->SetValue("Values", "renderVolumetricLight", static_cast<int>(renderVolumetricLight));
				m_volumeRaycastMaterial->SetTexture("densityTexture", m_tripleData.densityTexture3d[readDataIndex]);
				m_volumeRaycastMaterial->SetTexture("opticalDepthTexture", m_tripleData.opticalDepthTexture3d[readDataIndex]);

            	// Draw density cube mesh:
				Float4x4 densityCubeLocalToWorld = localToWorld
					* Float4x4::Translate(fluidBounds.localBounds.center)
					* fluidBounds.GetRotation4x4()
					* Float4x4::Scale(fluidBounds.localBounds.GetSize());
				DrawData drawData(densityCubeLocalToWorld, m_volumetricDensityCube, m_volumeRaycastMaterial, false, false);
				Renderer::DrawMesh(drawData);
				break;
			}
			case RenderMode::water:
			{
				const RotatedBounds& fluidBounds = m_tripleData.fluidBounds[readDataIndex];
				Float4x4 fluidToWorld = localToWorld
					* Float4x4::Translate(fluidBounds.localBounds.center)
					* fluidBounds.GetRotation4x4();
				Float3 fluidHalfSize = 0.5f * fluidBounds.localBounds.GetSize();

				CallProperties callProperties = Compute::PostRender::DispatchPostProcessingShader(m_waterComputeShader, Uint3(emberCore::Renderer::GetRenderWidth(), emberCore::Renderer::GetRenderHeight(), 1));
				callProperties.SetValue("CallValues", "worldToFluidMatrix", fluidToWorld.Inverse());
				callProperties.SetValue("CallValues", "fluidBoundsMin", -fluidHalfSize);
				callProperties.SetValue("CallValues", "fluidBoundsMax", fluidHalfSize);
				callProperties.SetValue("CallValues", "surfaceDensity", m_waterSurfaceDensity);
				callProperties.SetValue("CallValues", "indexOfRefraction", m_waterIndexOfRefraction);
				callProperties.SetValue("CallValues", "absorption", m_waterAbsorption);
				callProperties.SetValue("CallValues", "stepCount", static_cast<int>(m_waterStepCount));
				callProperties.SetValue("CallValues", "refinementStepCount", static_cast<int>(m_waterRefinementStepCount));
				callProperties.SetValue("CallValues", "stepLength", m_waterStepLength);
				callProperties.SetValue("CallValues", "surfaceInteractions", static_cast<int>(m_waterSurfaceInteractions));
				callProperties.SetTexture("densityTexture", m_tripleData.densityTexture3d[readDataIndex]);
				callProperties.SetTexture("environmentMap", m_environmentMap);
				break;
			}
		default:
			break;
		}
	}



	// Setters:
    // Management:
	void SphFluid3dGpu::Reset()
	{
		if (m_benchmarkState != BenchmarkState::idle)
		{
			EndBenchmark();
			LOG_INFO("SPH 3D GPU benchmark cancelled by reset.");
		}
		m_reset = true;
	}
	void SphFluid3dGpu::SetIsRunning(bool isRunning)
	{
		if (!isRunning && GetIsBenchmarking())
		{
			EndBenchmark();
			LOG_INFO("SPH 3D GPU benchmark cancelled by stopping the simulation.");
		}
		m_isRunning = isRunning;
	}
	void SphFluid3dGpu::SetUseHashGridOptimization(bool useGridOptimization)
	{
		if (m_settings.useHashGridOptimization != useGridOptimization)
		{
			m_settings.useHashGridOptimization = useGridOptimization;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetFluidBounds(const RotatedBounds& bounds)
	{
		if (m_settings.fluidBounds != bounds)
		{
			m_settings.fluidBounds = bounds;
			SetAttractorPoint(m_settings.fluidBounds.localBounds.center);
		}
	}
	void SphFluid3dGpu::SetEnvironmentMap(Texture environmentMap)
	{
		m_environmentMap = environmentMap;
	}
    // Time:
	void SphFluid3dGpu::SetTimeScale(float timeScale)
	{
		m_timeScale = timeScale;
	}
	void SphFluid3dGpu::SetPhysicsTimeScale(float physicsTimeScale)
	{
		physicsTimeScale = math::Max(1e-4f, physicsTimeScale);
		if (m_physicsTimeScale != physicsTimeScale)
		{
			m_physicsTimeScale = physicsTimeScale;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetSolverType(SphFluid3dGpuSolver::SolverType solverType)
	{
		switch (solverType)
		{
		case SphFluid3dGpuSolver::SolverType::leapFrog:
		case SphFluid3dGpuSolver::SolverType::velocityVerlet:
		case SphFluid3dGpuSolver::SolverType::rungeKutta2:
			m_settings.solverType = solverType;
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
    // Fluid:
	void SphFluid3dGpu::SetParticleCount(int particleCount)
	{
		particleCount = math::Max(1, particleCount);
		if (m_particleCount != particleCount)
		{
			m_particleCount = particleCount;
			m_gpuSettingsDirty = true;
			m_reset = true;
		}
	}
	void SphFluid3dGpu::SetInitialDistributionRadius(float initialDistributionRadius)
	{
		initialDistributionRadius = math::Max(1e-4f, initialDistributionRadius);
		if (m_initialDistributionRadius != initialDistributionRadius)
		{
			m_initialDistributionRadius = initialDistributionRadius;
			m_reset = true;
		}
	}
	void SphFluid3dGpu::SetInitialDistributionPosition(const Float3& initialDistributionPosition)
	{
		if (m_initialDistributionPosition != initialDistributionPosition)
		{
			m_initialDistributionPosition = initialDistributionPosition;
			m_reset = true;
		}
	}
	void SphFluid3dGpu::SetEffectRadius(float effectRadius)
	{
		effectRadius = math::Max(1e-4f, effectRadius);
		if (m_settings.effectRadius != effectRadius)
		{
			m_settings.effectRadius = effectRadius;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetMass(float mass)
	{
		mass = math::Max(1e-4f, mass);
		if (m_settings.mass != mass)
		{
			m_settings.mass = mass;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetViscosity(float viscosity)
	{
		if (m_settings.viscosity != viscosity)
		{
			m_settings.viscosity = viscosity;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetSurfaceTension(float surfaceTension)
	{
		if (m_settings.surfaceTension != surfaceTension)
		{
			m_settings.surfaceTension = surfaceTension;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetCollisionDampening(float collisionDampening)
	{
		if (m_settings.collisionDampening != collisionDampening)
			m_settings.collisionDampening = collisionDampening;
	}
	void SphFluid3dGpu::SetTargetDensity(float targetDensity)
	{
		targetDensity = math::Max(1e-4f, targetDensity);
		if (m_settings.targetDensity != targetDensity)
		{
			m_settings.targetDensity = targetDensity;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetPressureMultiplier(float pressureMultiplier)
	{
		if (m_settings.pressureMultiplier != pressureMultiplier)
		{
			m_settings.pressureMultiplier = pressureMultiplier;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetNearPressureRatio(float nearPressureRatio)
	{
		nearPressureRatio = math::Max(0.0f, nearPressureRatio);
		if (m_settings.nearPressureRatio != nearPressureRatio)
		{
			m_settings.nearPressureRatio = nearPressureRatio;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetMaxVelocity(float maxVelocity)
	{
		maxVelocity = math::Max(1e-4f, maxVelocity);
		if (m_settings.maxVelocity != maxVelocity)
		{
			m_settings.maxVelocity = maxVelocity;
			m_gpuSettingsDirty = true;
		}
	}
    // Forces:
	void SphFluid3dGpu::SetGravity(float gravity)
	{
		if (m_settings.gravity != gravity)
		{
			m_settings.gravity = gravity;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetAttractorRadius(float attractorRadius)
	{
		attractorRadius = math::Max(1e-4f, attractorRadius);
		if (m_attractor.radius != attractorRadius)
		{
			m_attractor.radius = attractorRadius;
			if (!m_attractorSphereMesh.IsEmpty())
				UpdateAttractorSphereMesh();
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetAttractorStrength(float attractorStrength)
	{
		attractorStrength = math::Max(1e-4f, attractorStrength);
		if (m_attractor.strength != attractorStrength)
		{
			m_attractor.strength = attractorStrength;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetAttractorState(int attractorState)
	{
		m_attractor.state = attractorState;
	}
	void SphFluid3dGpu::SetAttractorPoint(const Float3& attractorPoint)
	{
		m_attractor.point = attractorPoint;
	}
	// Visuals:
	void SphFluid3dGpu::SetRenderMode(SphFluid3dGpu::RenderMode renderMode)
	{
		if (m_renderMode != renderMode)
		{
			m_renderMode = renderMode;
			m_pendingRenderRefresh = true;
		}
	}
    // Particles:
	void SphFluid3dGpu::SetColorMode(int colorMode)
	{
		colorMode = math::Clamp(colorMode, 0, 3);
		if (m_colorMode != colorMode)
		{
			m_colorMode = colorMode;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetVisualRadius(float visualRadius)
	{
		visualRadius = math::Max(0.01f, visualRadius);
		if (m_visualRadius != visualRadius)
		{
			m_visualRadius = visualRadius;
			m_gpuSettingsDirty = true;
		}
	}
    // Cloud:
	void SphFluid3dGpu::SetVolumetricDensityResolution(const Uint3& volumetricDensityResolution)
	{
		Uint3 resolution = Uint3::Max(volumetricDensityResolution, Uint3::one);
		if (m_volumetricDensityResolution != resolution)
		{
			m_volumetricDensityResolution = resolution;
			m_pendingVolumetricDensityResolutionChange = true;
		}
	}
	void SphFluid3dGpu::SetVolumetricDensityRayStepLength(float volumetricDensityRayStepLength)
	{
		volumetricDensityRayStepLength = math::Max(1e-4f, volumetricDensityRayStepLength);
		if (m_volumetricDensityRayStepLength != volumetricDensityRayStepLength)
		{
			m_volumetricDensityRayStepLength = volumetricDensityRayStepLength;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetVolumetricDensityAbsorption(float volumetricDensityAbsorption)
	{
		volumetricDensityAbsorption = math::Max(1e-4f, volumetricDensityAbsorption);
		if (m_volumetricDensityAbsorption != volumetricDensityAbsorption)
		{
			m_volumetricDensityAbsorption = volumetricDensityAbsorption;
			m_pendingRenderRefresh = true;
		}
	}
	void SphFluid3dGpu::SetVolumetricScattering(const Float3& volumetricScattering)
	{
		Float3 scattering = Float3::Max(Float3::zero, volumetricScattering);
		if (m_volumetricScattering != scattering)
		{
			m_volumetricScattering = scattering;
			m_gpuSettingsDirty = true;
			m_pendingRenderRefresh = true;
		}
	}
	void SphFluid3dGpu::SetVolumetricLightMultiplier(float volumetricLightMultiplier)
	{
		volumetricLightMultiplier = math::Max(0.0f, volumetricLightMultiplier);
		if (m_volumetricLightMultiplier != volumetricLightMultiplier)
		{
			m_volumetricLightMultiplier = volumetricLightMultiplier;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid3dGpu::SetRenderVolumetricLight(bool renderVolumetricLight)
	{
		if (m_renderVolumetricLight != renderVolumetricLight)
		{
			m_renderVolumetricLight = renderVolumetricLight;
			m_pendingRenderRefresh = true;
		}
	}
	void SphFluid3dGpu::SetVolumetricLightingResolution(const Uint3& volumetricLightingResolution)
	{
		Uint3 resolution = Uint3::Max(volumetricLightingResolution, Uint3::one);
		if (m_volumetricLightingResolution != resolution)
		{
			m_volumetricLightingResolution = resolution;
			m_pendingVolumetricLightingResolutionChange = true;
		}
	}
	// Water:
	void SphFluid3dGpu::SetWaterSurfaceDensity(float waterSurfaceDensity)
	{
		m_waterSurfaceDensity = math::Max(1e-4f, waterSurfaceDensity);
	}
	void SphFluid3dGpu::SetWaterIndexOfRefraction(float waterIndexOfRefraction)
	{
		m_waterIndexOfRefraction = math::Max(1e-4f, waterIndexOfRefraction);
	}
	void SphFluid3dGpu::SetWaterAbsorption(const Float3& waterAbsorption)
	{
		m_waterAbsorption = waterAbsorption;
	}
	void SphFluid3dGpu::SetWaterStepCount(uint32_t waterStepCount)
	{
		m_waterStepCount = math::Max(uint32_t(1), waterStepCount);
	}
	void SphFluid3dGpu::SetWaterRefinementStepCount(uint32_t waterRefinementStepCount)
	{
		m_waterRefinementStepCount = math::Max(uint32_t(0), waterRefinementStepCount);
	}
	void SphFluid3dGpu::SetWaterStepLength(float waterStepLength)
	{
		m_waterStepLength = math::Max(0.01f, waterStepLength);
	}
	void SphFluid3dGpu::SetWaterSurfaceInteractions(uint32_t waterSurfaceInteractions)
	{
		m_waterSurfaceInteractions = math::Clamp(waterSurfaceInteractions, uint32_t(1), uint32_t(6));
	}



	// Getters:
    // Management:
	bool SphFluid3dGpu::GetIsRunning() const
	{
		return m_isRunning;
	}
	bool SphFluid3dGpu::GetUseGridOptimization() const
	{
		return m_settings.useHashGridOptimization;
	}
	RotatedBounds SphFluid3dGpu::GetFluidBounds() const
	{
		return m_settings.fluidBounds;
	}
	// Benchmark:
	bool SphFluid3dGpu::GetIsBenchmarking() const
	{
		return m_benchmarkState != BenchmarkState::idle;
	}
	double SphFluid3dGpu::GetBenchmarkRemainingTime() const
	{
		return std::max(0.0, benchmarkDuration - m_benchmarkElapsedTime);
	}
    // Time:
	float SphFluid3dGpu::GetTimeScale() const
	{
		return m_timeScale;
	}
	float SphFluid3dGpu::GetPhysicsTimeScale() const
	{
		return m_physicsTimeScale;
	}
	uint32_t SphFluid3dGpu::GetTimeStep() const
	{
		return m_timeStep;
	}
	SphFluid3dGpuSolver::SolverType SphFluid3dGpu::GetSolverType() const
	{
		return m_settings.solverType;
	}
    // Fluid:
	int SphFluid3dGpu::GetParticleCount() const
	{
		return m_particleCount;
	}
	float SphFluid3dGpu::GetInitialDistributionRadius() const
	{
		return m_initialDistributionRadius;
	}
	Float3 SphFluid3dGpu::GetInitialDistributionPosition() const
	{
		return m_initialDistributionPosition;
	}
	float SphFluid3dGpu::GetEffectRadius() const
	{
		return m_settings.effectRadius;
	}
	float SphFluid3dGpu::GetMass() const
	{
		return m_settings.mass;
	}
	float SphFluid3dGpu::GetViscosity() const
	{
		return m_settings.viscosity;
	}
	float SphFluid3dGpu::GetSurfaceTension() const
	{
		return m_settings.surfaceTension;
	}
	float SphFluid3dGpu::GetCollisionDampening() const
	{
		return m_settings.collisionDampening;
	}
	float SphFluid3dGpu::GetTargetDensity() const
	{
		return m_settings.targetDensity;
	}
	float SphFluid3dGpu::GetPressureMultiplier() const
	{
		return m_settings.pressureMultiplier;
	}
	float SphFluid3dGpu::GetNearPressureRatio() const
	{
		return m_settings.nearPressureRatio;
	}
	float SphFluid3dGpu::GetMaxVelocity() const
	{
		return m_settings.maxVelocity;
	}
    // Forces:
	float SphFluid3dGpu::GetGravity() const
	{
		return m_settings.gravity;
	}
	float SphFluid3dGpu::GetAttractorRadius() const
	{
		return m_attractor.radius;
	}
	float SphFluid3dGpu::GetAttractorStrength() const
	{
		return m_attractor.strength;
	}
    int SphFluid3dGpu::GetAttractorState() const
    {
        return m_attractor.state;
    }
    Float3 SphFluid3dGpu::GetAttractorPoint() const
    {
        return m_attractor.point;
    }
	// Visuals:
	SphFluid3dGpu::RenderMode SphFluid3dGpu::GetRenderMode() const
	{
		return m_renderMode;
	}
    // Particles:
	int SphFluid3dGpu::GetColorMode() const
	{
		return m_colorMode;
	}
	float SphFluid3dGpu::GetVisualRadius() const
	{
		return m_visualRadius;
	}
    // Cloud:
	Uint3 SphFluid3dGpu::GetVolumetricDensityResolution() const
	{
		return m_volumetricDensityResolution;
	}
	float SphFluid3dGpu::GetVolumetricDensityRayStepLength() const
	{
        return m_volumetricDensityRayStepLength;
	}
    float SphFluid3dGpu::GetVolumetricDensityAbsorption() const
    {
        return m_volumetricDensityAbsorption;
    }
    Float3 SphFluid3dGpu::GetVolumetricScattering() const
    {
        return m_volumetricScattering;
    }
	float SphFluid3dGpu::GetVolumetricLightMultiplier() const
	{
		return m_volumetricLightMultiplier;
	}
	bool SphFluid3dGpu::GetRenderVolumetricLight() const
	{
		return m_renderVolumetricLight;
	}
	Uint3 SphFluid3dGpu::GetVolumetricLightingResolution() const
	{
		return m_volumetricLightingResolution;
	}
	// Water:
	float SphFluid3dGpu::GetWaterSurfaceDensity() const
	{
		return m_waterSurfaceDensity;
	}
	float SphFluid3dGpu::GetWaterIndexOfRefraction() const
	{
		return m_waterIndexOfRefraction;
	}
	Float3 SphFluid3dGpu::GetWaterAbsorption() const
	{
		return m_waterAbsorption;
	}
	uint32_t SphFluid3dGpu::GetWaterStepCount() const
	{
		return m_waterStepCount;
	}
	uint32_t SphFluid3dGpu::GetWaterRefinementStepCount() const
	{
		return m_waterRefinementStepCount;
	}
	float SphFluid3dGpu::GetWaterStepLength() const
	{
		return m_waterStepLength;
	}
	uint32_t SphFluid3dGpu::GetWaterSurfaceInteractions() const
	{
		return m_waterSurfaceInteractions;
	}



	// Debugging:
	void SphFluid3dGpu::Benchmark()
	{
		// Always use same camera setup for consistency:
		Camera* pCamera = World::GetActiveCamera().Get();
		if (pCamera == nullptr)
		{
			LOG_WARN("Cannot benchmark SPH 3D GPU without an active camera.");
			return;
		}
		Reset();
		m_benchmarkCameraControllerWasEnabled = false;
		if (CameraController* pController = pCamera->GetComponent<CameraController>().Get())
		{
			m_benchmarkCameraControllerWasEnabled = pController->GetIsEnabled();
			pController->SetIsEnabled(false);
		}

		// Match the initial camera transform in Fluid3dScene:
		Float3 position(25.0f, -25.0f, 10.0f);
		Float3x3 rotation = Float3x3::RotateThreeLeg(Float3::down, -position + 8.0f * Float3::down, Float3::forward, Float3::up);
		pCamera->GetTransform()->SetWorldPosition(position);
		pCamera->GetTransform()->SetWorldRotation(rotation);

		// Set benchmark stats to 0:
		m_isRunning = false;
		SetAttractorState(0);
		m_benchmarkState = BenchmarkState::waitingForReset;
		m_benchmarkElapsedTime = 0.0;
		m_benchmarkMinFps = 0.0;
		m_benchmarkMaxFps = 0.0;
		m_benchmarkFrameCount = 0;
		LOG_INFO("SPH 3D GPU benchmark: waiting for the simulation reset.");
	}
	void SphFluid3dGpu::Print()
	{
		LOG_INFO("Printing:");
		SetIsRunning(false);

		std::vector<float> densities(m_particleCount);
		m_tripleData.densityBuffer.Download(m_tripleBufferState.GetSrcIndex(), densities);
		std::vector<Float3> positions(m_particleCount);
		m_tripleData.positionBuffer.Download(m_tripleBufferState.GetSrcIndex(), positions);
		std::vector<Float3> forceDensities(m_particleCount);
		m_scratchData.forceDensityBuffer.Download(forceDensities);

		for (int i = 0; i < m_particleCount; i++)
			LOG_TRACE("positions[{}] = {}, density[{}] = {}, forceDensity[{}] = {}", i, positions[i].ToString(), i, densities[i], i, forceDensities[i].ToString());
	}



	// Private Methods:
	// Benchmark:
	void SphFluid3dGpu::UpdateBenchmark()
	{
		if (m_benchmarkState == BenchmarkState::waitingForReset)
		{
			if (!m_reset)
			{
				m_isRunning = true;
				m_benchmarkState = BenchmarkState::running;
				LOG_INFO("SPH 3D GPU benchmark: measuring FPS for 10 seconds.");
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
			case SphFluid3dGpuSolver::SolverType::leapFrog:
				solverName = "LeapFrog";
				break;
			case SphFluid3dGpuSolver::SolverType::velocityVerlet:
				solverName = "VelocityVerlet";
				break;
			case SphFluid3dGpuSolver::SolverType::rungeKutta2:
				solverName = "RungeKutta2";
				break;
			}
			LOG_INFO("SPH 3D GPU benchmark ({}): {} particles, {:.3f} seconds, {} frames. FPS min: {:.2f}, max: {:.2f}, average: {:.2f}.", solverName, m_particleCount, m_benchmarkElapsedTime, m_benchmarkFrameCount, m_benchmarkMinFps, m_benchmarkMaxFps, averageFps);
		}
	}
	void SphFluid3dGpu::EndBenchmark()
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

	// Reset and rendering:
	void SphFluid3dGpu::UpdateAttractorSphereMesh()
	{
		m_attractorSphereMesh = MeshGenerator::CubeSphere(m_attractor.radius, 3, "attractorSphere");
	}
	void SphFluid3dGpu::ApplyGpuSettings()
	{
		// Copying settings must not write to borrowed shader and material bindings.
		if (!m_gpuSettingsDirty)
			return;

		m_computeShaders.SetUseHashGridOptimization(m_settings.useHashGridOptimization);
		const int hashGridSize = math::NextPrimeAbove(2 * m_particleCount);
		m_computeShaders.SetHashGridSize(hashGridSize);
		m_computeShaders.SetEffectRadius(m_settings.effectRadius);
		m_computeShaders.SetMass(m_settings.mass);
		m_computeShaders.SetViscosity(m_physicsTimeScale * m_settings.viscosity);
		m_computeShaders.SetSurfaceTension(m_physicsTimeScale * m_physicsTimeScale * m_settings.surfaceTension);
		m_computeShaders.SetTargetDensity(m_settings.targetDensity);
		m_particleMaterial->SetValue("Values", "targetDensity", m_settings.targetDensity);
		m_computeShaders.SetPressureMultiplier(m_physicsTimeScale * m_physicsTimeScale * m_settings.pressureMultiplier);
		m_computeShaders.SetNearPressureRatio(m_settings.nearPressureRatio);
		m_computeShaders.SetMaxVelocity(m_physicsTimeScale * m_settings.maxVelocity);
		m_particleMaterial->SetValue("Values", "maxVelocity", m_physicsTimeScale * m_settings.maxVelocity);
		m_computeShaders.SetGravity(m_physicsTimeScale * m_physicsTimeScale * m_settings.gravity);
		m_computeShaders.SetAttractorRadius(m_attractor.radius);
		m_computeShaders.SetAttractorStrength(m_physicsTimeScale * m_physicsTimeScale * m_attractor.strength);
		m_particleMaterial->SetValue("Values", "colorMode", m_colorMode);
		m_particleMaterial->SetValue("Values", "renderWidth", 2.0f * m_visualRadius);
		m_particleMaterial->GetShadowMaterial()->SetValue("Values", "renderWidth", 2.0f * m_visualRadius);
		m_volumeRaycastMaterial->SetValue("Values", "rayStepLengthSimulation", m_volumetricDensityRayStepLength);
		m_volumeRaycastMaterial->SetValue("Values", "scattering", m_volumetricScattering);
		m_volumeRaycastMaterial->SetValue("Values", "volumetricLightMultiplier", m_volumetricLightMultiplier);
		m_gpuSettingsDirty = false;
	}
	void SphFluid3dGpu::DispatchReset()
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
		m_tripleData.Reallocate(m_particleCount, m_volumetricDensityResolution, m_volumetricLightingResolution);

		// Reset all buffer slots:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(m_computeShaders.computeType, m_computeShaders.sessionID);
		for (uint32_t i = 0; i < PhysicsTripleBufferState::bufferCount; i++)
		{
			SphFluid3dGpuSolver::ResetData(m_computeShaders, m_scratchData, m_tripleData, i, m_initialDistributionRadius, m_initialDistributionPosition);
			if (m_renderMode == RenderMode::cloud || m_renderMode == RenderMode::water)
				DispatchVolumetricRenderData(m_computeShaders, i);
			else
				m_tripleData.hasOpticalDepthTexture3d[i] = false;
			Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(m_computeShaders.computeType, m_computeShaders.sessionID);
		}
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(m_computeShaders.computeType, m_computeShaders.sessionID);

		m_pendingRenderRefresh = false;
		m_isRunning = false;
	}
	void SphFluid3dGpu::RefreshRenderData()
	{
		if (m_renderMode == RenderMode::cloud || m_renderMode == RenderMode::water)
		{
			// Finish particle writes and graphics reads before rebuilding the current read slot.
			Compute::Physics::WaitForFinish();
			m_tripleBufferState.PublishFinishedWrites();
			if (m_lastRenderFrameIndex != PhysicsTripleBufferState::invalidFrameIndex)
				Renderer::WaitForFrameFinished(m_lastRenderFrameIndex);

			SphFluid3dGpuSolver::ComputeShaders computeShaders = m_computeShaders;
			computeShaders.computeType = ComputeType::async;
			computeShaders.sessionID = Compute::Async::CreateComputeSession();
			DispatchVolumetricRenderData(computeShaders, m_tripleBufferState.GetReadIndex());
			Compute::Async::SubmitComputeSessionAndWait(computeShaders.sessionID);
		}
		m_pendingRenderRefresh = false;
	}
	void SphFluid3dGpu::DispatchVolumetricRenderData(SphFluid3dGpuSolver::ComputeShaders& computeShaders, uint32_t dataIndex)
	{
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		m_tripleData.fluidBounds[dataIndex] = m_settings.fluidBounds;
		m_tripleData.extinctionCoefficients[dataIndex] = Float3(m_volumetricDensityAbsorption) + m_volumetricScattering;
		SphFluid3dGpuSolver::ComputeDensityTexture3d(computeShaders, m_scratchData, m_tripleData, dataIndex);
		RotatedBounds lightBounds;
		if (m_renderVolumetricLight && TryGetDirectionalLightBounds(lightBounds))
		{
			m_tripleData.opticalDepthBounds[dataIndex] = lightBounds;
			m_tripleData.hasOpticalDepthTexture3d[dataIndex] = true;
			Compute::DispatchBarrierWaitStorageWriteBeforeSampleReadStorageWrite(computeShaders.computeType, computeShaders.sessionID);
			SphFluid3dGpuSolver::ComputeOpticalDepthTexture3d(computeShaders, m_tripleData, dataIndex);
		}
		else
			m_tripleData.hasOpticalDepthTexture3d[dataIndex] = false;
	}
	bool SphFluid3dGpu::TryGetDirectionalLightBounds(RotatedBounds& lightBounds)
	{
		emberCommon::DirectionalLight directionalLight;
		if (!Renderer::TryGetDirectionalLight(directionalLight, 0))
			return false;

		Float3 lightDirection = Float3(GetTransform()->GetWorldToLocalMatrix() * Float4(directionalLight.direction, 0.0f)).Normalize();
		Float3x3 lightBoundsRotation = Float3x3::RotateFromTo(Float3::up, lightDirection);
		Float3x3 inverseLightBoundsRotation = lightBoundsRotation.Inverse();
		Float3 boundsCenter = m_settings.fluidBounds.localBounds.center;
		std::array<Float3, 8> corners = m_settings.fluidBounds.GetCorners();
		for (Float3& corner : corners)
			corner = boundsCenter + inverseLightBoundsRotation * (corner - boundsCenter);
		lightBounds = RotatedBounds(Bounds(corners.data()), lightBoundsRotation);
		return true;
	}
}