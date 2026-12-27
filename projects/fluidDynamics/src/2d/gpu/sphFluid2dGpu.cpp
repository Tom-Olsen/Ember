#include "sphFluid2dGpu.h"
#include "logger.h"
#include "reflection.h"
#include "sphFluid2dGpuEditorWindow.h"
#include "world.h"



namespace fluidDynamics
{
	// Public Methods:
	// Constructor/Destructor:
	SphFluid2dGpu::SphFluid2dGpu()
	{
		// Management:
		m_timeScale = 2.0f;
		m_particleCount = 10000;

		// Settings:
		m_settings.useHashGridOptimization = false;
		m_settings.effectRadius = 0.3f;
		m_settings.mass = 1.0f;
		m_settings.viscosity = 3.0f;
		m_settings.surfaceTension = 0.5f;
		m_settings.collisionDampening = 0.80f;
		m_settings.targetDensity = 25.0f;
		m_settings.pressureMultiplier = 40.0f;
		m_settings.nearPressureRatio = 0.1f;
		m_settings.gravity = 1.0f;
		m_settings.maxVelocity = 10.0f;
		m_settings.fluidBounds = Bounds(Float3::zero, Float3(16.0f, 9.0f, 0.01f));

		// User Interaction:
		m_attractor.radius = 3.0f;
		m_attractor.strength = 2.0f;

		// Visuals:
		m_colorMode = 0;
		m_initialDistributionRadius = 6.0f;
		m_visualRadius = 0.25f;
	}
	SphFluid2dGpu::~SphFluid2dGpu()
	{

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
			.Property<&SphFluid2dGpu::GetTimeScale, &SphFluid2dGpu::SetTimeScale>("timeScale").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetUseGridOptimization, &SphFluid2dGpu::SetUseHashGridOptimization>("useHashGridOptimization").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetParticleCount, &SphFluid2dGpu::SetParticleCount>("particleCount").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetEffectRadius, &SphFluid2dGpu::SetEffectRadius>("effectRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetMass, &SphFluid2dGpu::SetMass>("mass").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetViscosity, &SphFluid2dGpu::SetViscosity>("viscosity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetSurfaceTension, &SphFluid2dGpu::SetSurfaceTension>("surfaceTension").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetCollisionDampening, &SphFluid2dGpu::SetCollisionDampening>("collisionDampening").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetTargetDensity, &SphFluid2dGpu::SetTargetDensity>("targetDensity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetPressureMultiplier, &SphFluid2dGpu::SetPressureMultiplier>("pressureMultiplier").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetNearPressureRatio, &SphFluid2dGpu::SetNearPressureRatio>("nearPressureRatio").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetGravity, &SphFluid2dGpu::SetGravity>("gravity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetMaxVelocity, &SphFluid2dGpu::SetMaxVelocity>("maxVelocity").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetFluidBounds, &SphFluid2dGpu::SetFluidBounds>("fluidBounds").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorRadius, &SphFluid2dGpu::SetAttractorRadius>("attractorRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetAttractorStrength, &SphFluid2dGpu::SetAttractorStrength>("attractorStrength").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetColorMode, &SphFluid2dGpu::SetColorMode>("colorMode").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetInitialDistributionRadius, &SphFluid2dGpu::SetInitialDistributionRadius>("initialDistributionRadius").Serializable().Inspectable()
			.Property<&SphFluid2dGpu::GetVisualRadius, &SphFluid2dGpu::SetVisualRadius>("visualRadius").Serializable().Inspectable()
			// Owned resources. Not serialized, as OnCreate() creates them. Registered so handles to them get redirected when copying:
			.Property<&SphFluid2dGpu::m_particleMesh>("particleMesh")
			.Property<&SphFluid2dGpu::m_ringMesh>("ringMesh")
			.Property<&SphFluid2dGpu::m_ringMaterial>("ringMaterial");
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
		ApplyGpuSettings();
		if (m_reset)
		{
			DispatchReset();
			return;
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
		while (restTime > 0.0f)
		{
			float deltaT = math::Min(dt, restTime);
			SphFluid2dGpuSolver::TimeStepRungeKutta2(deltaT, m_settings, m_attractor, m_computeShaders, m_scratchData, m_tripleData, sourceDataIndex, destinationDataIndex);
			m_tripleBufferState.CommitWrite(Compute::Physics::GetActiveSessionID());
			sourceDataIndex = m_tripleBufferState.GetSrcIndex();
			destinationDataIndex = m_tripleBufferState.GetDstIndex();
			restTime -= deltaT;
		}
		m_timeStep++;
	}
	void SphFluid2dGpu::Update()
	{
		// Detect framerate crash:
		if (m_isRunning && Time::GetDeltaTime() > 0.1f)
		{
			m_isRunning = false;
			LOG_TRACE("Stopped simulation due to framerate crash.");
		}

		// Keyboard interactions:
		if (EventSystem::KeyDown(Input::Key::Space))
		{
			m_isRunning = !m_isRunning;
			if (m_isRunning)
				LOG_TRACE("Simulation running.");
			else
				LOG_TRACE("Simulation stopped.");
		}
		if (EventSystem::KeyDown(Input::Key::Delete))
		{
			m_reset = true;
			LOG_TRACE("Simulation stopped and reset.");
		}

		// Reset:
		if (m_reset)
			return;
		ApplyGpuSettings();
		m_tripleBufferState.PublishFinishedWrites();

		// Mouse scrolling:
		float mouseScroll = EventSystem::MouseScrollY();
		if (mouseScroll != 0)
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
		if (pCamera != nullptr && (EventSystem::MouseHeld(Input::MouseButton::Left) ^ EventSystem::MouseHeld(Input::MouseButton::Right)))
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
		Gizmo::DrawBounds(localToWorldMatrix, m_settings.fluidBounds, 0.01f);
		m_tripleBufferState.MarkRead();
		uint32_t readDataIndex = m_tripleBufferState.GetReadIndex();
		m_particleMaterial->SetBuffer("positionBuffer", m_tripleData.positionBuffer.GetBuffer(readDataIndex));
		m_particleMaterial->SetBuffer("velocityBuffer", m_tripleData.velocityBuffer.GetBuffer(readDataIndex));
		m_particleMaterial->SetBuffer("densityBuffer", m_tripleData.densityBuffer.GetBuffer(readDataIndex));
		m_particleMaterial->SetBuffer("normalBuffer", m_tripleData.normalBuffer.GetBuffer(readDataIndex));
		m_particleMaterial->SetBuffer("curvatureBuffer", m_tripleData.curvatureBuffer.GetBuffer(readDataIndex));
		DrawData drawData(localToWorldMatrix, m_particleMesh, m_particleMaterial, m_particleCount, InstanceBuffer(), false, false);
		Renderer::DrawMesh(drawData, m_callProperties);
	}



	// Setters:
	void SphFluid2dGpu::Reset()
	{
		m_reset = true;
	}
	void SphFluid2dGpu::SetIsRunning(bool isRunning)
	{
		m_isRunning = isRunning;
	}
	void SphFluid2dGpu::SetTimeScale(float timeScale)
	{
		m_timeScale = timeScale;
	}
	void SphFluid2dGpu::SetUseHashGridOptimization(bool useGridOptimization)
	{
		if (m_settings.useHashGridOptimization != useGridOptimization)
		{
			m_settings.useHashGridOptimization = useGridOptimization;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetParticleCount(int particleCount)
	{
		particleCount = math::Max(1, particleCount);
		if (m_particleCount != particleCount)
		{
			m_particleCount = particleCount;
			m_gpuSettingsDirty = true;
			m_reset = true;
		}
	}
	void SphFluid2dGpu::SetEffectRadius(float effectRadius)
	{
		effectRadius = math::Max(1e-4f, effectRadius);
		if (m_settings.effectRadius != effectRadius)
		{
			m_settings.effectRadius = effectRadius;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetMass(float mass)
	{
		mass = math::Max(1e-4f, mass);
		if (m_settings.mass != mass)
		{
			m_settings.mass = mass;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetViscosity(float viscosity)
	{
		if (m_settings.viscosity != viscosity)
		{
			m_settings.viscosity = viscosity;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetSurfaceTension(float surfaceTension)
	{
		if (m_settings.surfaceTension != surfaceTension)
		{
			m_settings.surfaceTension = surfaceTension;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetCollisionDampening(float collisionDampening)
	{
		if (m_settings.collisionDampening != collisionDampening)
		{
			m_settings.collisionDampening = collisionDampening;
			m_gpuSettingsDirty = true;
		}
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
		if (m_settings.pressureMultiplier != pressureMultiplier)
		{
			m_settings.pressureMultiplier = pressureMultiplier;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetNearPressureRatio(float nearPressureRatio)
	{
		nearPressureRatio = math::Max(0.0f, nearPressureRatio);
		if (m_settings.nearPressureRatio != nearPressureRatio)
		{
			m_settings.nearPressureRatio = nearPressureRatio;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetGravity(float gravity)
	{
		if (m_settings.gravity != gravity)
		{
			m_settings.gravity = gravity;
			m_gpuSettingsDirty = true;
		}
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
	void SphFluid2dGpu::SetFluidBounds(const Bounds& bounds)
	{
		if (m_settings.fluidBounds != bounds)
		{
			m_settings.fluidBounds = bounds;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetAttractorRadius(float attractorRadius)
	{
		attractorRadius = math::Max(1e-4f, attractorRadius);
		if (m_attractor.radius != attractorRadius)
		{
			m_attractor.radius = attractorRadius;
			if (!m_ringMesh.IsEmpty())
				UpdateRingMesh();
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetAttractorStrength(float attractorStrength)
	{
		attractorStrength = math::Max(1e-4f, attractorStrength);
		if (m_attractor.strength != attractorStrength)
		{
			m_attractor.strength = attractorStrength;
			m_gpuSettingsDirty = true;
		}
	}
	void SphFluid2dGpu::SetAttractorState(int attractorState)
	{
		m_attractor.state = attractorState;
	}
	void SphFluid2dGpu::SetAttractorPoint(const Float2& attractorPoint)
	{
		m_attractor.point = attractorPoint;
	}
	void SphFluid2dGpu::SetColorMode(int colorMode)
	{
		colorMode = math::Clamp(colorMode, 0, 3);
		if (m_colorMode != colorMode)
		{
			m_colorMode = colorMode;
			m_gpuSettingsDirty = true;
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
	bool SphFluid2dGpu::GetIsRunning() const
	{
		return m_isRunning;
	}
	float SphFluid2dGpu::GetTimeScale() const
	{
		return m_timeScale;
	}
	bool SphFluid2dGpu::GetUseGridOptimization() const
	{
		return m_settings.useHashGridOptimization;
	}
	uint32_t SphFluid2dGpu::GetTimeStep() const
	{
		return m_timeStep;
	}
	int SphFluid2dGpu::GetParticleCount() const
	{
		return m_particleCount;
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
	float SphFluid2dGpu::GetGravity() const
	{
		return m_settings.gravity;
	}
	float SphFluid2dGpu::GetMaxVelocity() const
	{
		return m_settings.maxVelocity;
	}
	Bounds SphFluid2dGpu::GetFluidBounds() const
	{
		return m_settings.fluidBounds;
	}
	float SphFluid2dGpu::GetAttractorRadius() const
	{
		return m_attractor.radius;
	}
	float SphFluid2dGpu::GetAttractorStrength() const
	{
		return m_attractor.strength;
	}
	int SphFluid2dGpu::GetColorMode() const
	{
		return m_colorMode;
	}
	float SphFluid2dGpu::GetInitialDistributionRadius() const
	{
		return m_initialDistributionRadius;
	}
	float SphFluid2dGpu::GetVisualRadius() const
	{
		return m_visualRadius;
	}



	// Debugging:
	void SphFluid2dGpu::Print()
	{
		LOG_INFO("Printing:");
		m_isRunning = false;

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
	void SphFluid2dGpu::UpdateParticleMesh()
	{
		m_particleMesh = MeshGenerator::Quad().Scale(m_visualRadius);
	}
	void SphFluid2dGpu::UpdateRingMesh()
	{
		m_ringMesh = MeshGenerator::ArcFlatUv(m_attractor.radius - 0.1f, m_attractor.radius + 0.1f, Degrees(360.0f), 100, "attractorRing");
	}
	void SphFluid2dGpu::ApplyGpuSettings()
	{
		// Copying settings must not write to borrowed shader and material bindings.
		if (!m_gpuSettingsDirty)
			return;

		m_computeShaders.SetUseHashGridOptimization(m_settings.useHashGridOptimization);
		const int hashGridSize = math::NextPrimeAbove(2 * m_particleCount);
		m_computeShaders.SetHashGridSize(hashGridSize);
		m_computeShaders.SetEffectRadius(m_settings.effectRadius);
		m_computeShaders.SetMass(m_settings.mass);
		m_computeShaders.SetViscosity(m_settings.viscosity);
		m_computeShaders.SetSurfaceTension(m_settings.surfaceTension);
		m_computeShaders.SetCollisionDampening(m_settings.collisionDampening);
		m_computeShaders.SetTargetDensity(m_settings.targetDensity);
		m_particleMaterial->SetValue("Values", "targetDensity", m_settings.targetDensity);
		m_computeShaders.SetPressureMultiplier(m_settings.pressureMultiplier);
		m_computeShaders.SetNearPressureRatio(m_settings.nearPressureRatio);
		m_computeShaders.SetGravity(m_settings.gravity);
		m_computeShaders.SetMaxVelocity(m_settings.maxVelocity);
		m_particleMaterial->SetValue("Values", "maxVelocity", m_settings.maxVelocity);
		m_computeShaders.SetFluidBounds(m_settings.fluidBounds);
		m_computeShaders.SetAttractorRadius(m_attractor.radius);
		m_computeShaders.SetAttractorStrength(m_attractor.strength);
		m_particleMaterial->SetValue("Values", "colorMode", m_colorMode);
		m_gpuSettingsDirty = false;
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
			SphFluid2dGpuSolver::ResetData(m_computeShaders, m_scratchData, m_tripleData, i, m_initialDistributionRadius);
			Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(m_computeShaders.computeType, m_computeShaders.sessionID);
		}
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(m_computeShaders.computeType, m_computeShaders.sessionID);

		m_isRunning = false;
	}
}