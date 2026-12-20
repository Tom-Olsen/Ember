#include "sphFluid3dGpuSolver.h"
#include "logger.h"
#include <stdexcept>



namespace fluidDynamics
{
	// ScratchData struct:
	int SphFluid3dGpuSolver::ScratchData::ParticleCount()
	{
		return forceDensityBuffer.IsValid() ? forceDensityBuffer.GetCount() : 0;
	}
	void SphFluid3dGpuSolver::ScratchData::Reallocate(int particleCount)
	{
		int hashGridSize = math::NextPrimeAbove(2 * particleCount);

		if (particleCount != ParticleCount())
		{
			// Reallocate:
			cellKeyBuffer = BufferTyped<uint32_t>((uint32_t)particleCount, "cellKeyBuffer", BufferUsage::storage);
			startIndexBuffer = BufferTyped<uint32_t>((uint32_t)hashGridSize, "startIndexBuffer", BufferUsage::storage);
			sortPermutationBuffer = BufferTyped<uint32_t>((uint32_t)particleCount, "sortPermutationBuffer", BufferUsage::storage);
			forceDensityBuffer = BufferTyped<Float3>((uint32_t)particleCount, "forceDensityBuffer", BufferUsage::storage);
			nearDensityBuffer = BufferTyped<float>((uint32_t)particleCount, "nearDensityBuffer", BufferUsage::storage);
			tempBuffer0 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer0", BufferUsage::storage);
			tempBuffer1 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer1", BufferUsage::storage);
			tempBuffer2 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer2", BufferUsage::storage);
			tempBuffer3 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer3", BufferUsage::storage);
			tempBuffer4 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer4", BufferUsage::storage);
			tempBuffer5 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer5", BufferUsage::storage);
			tempBuffer6 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer6", BufferUsage::storage);
			tempBuffer7 = BufferTyped<Float3>((uint32_t)particleCount, "tempBuffer7", BufferUsage::storage);
			kp1Buffer = BufferTyped<Float3>((uint32_t)particleCount, "kp1Buffer", BufferUsage::storage);
			kv1Buffer = BufferTyped<Float3>((uint32_t)particleCount, "kv1Buffer", BufferUsage::storage);
			tempPositionBuffer = BufferTyped<Float3>((uint32_t)particleCount, "tempPositionBuffer", BufferUsage::storage);
			tempVelocityBuffer = BufferTyped<Float3>((uint32_t)particleCount, "tempVelocityBuffer", BufferUsage::storage);
		}
	}



	// TripleData struct:
	int SphFluid3dGpuSolver::TripleData::ParticleCount()
	{
		return positionBuffer.IsValid() ? positionBuffer.GetCount() : 0;
	}
	void SphFluid3dGpuSolver::TripleData::Reallocate(int particleCount, Uint3 densityResolution, Uint3 opticalDepthResolution)
	{
		if (particleCount != ParticleCount())
		{
			positionBuffer = TripleBuffer<Float3>((uint32_t)particleCount, "positionBuffer", BufferUsage::storage);
			velocityBuffer = TripleBuffer<Float3>((uint32_t)particleCount, "velocityBuffer", BufferUsage::storage);
			densityBuffer = TripleBuffer<float>((uint32_t)particleCount, "densityBuffer", BufferUsage::storage);
			normalBuffer = TripleBuffer<Float3>((uint32_t)particleCount, "normalBuffer", BufferUsage::storage);
			curvatureBuffer = TripleBuffer<float>((uint32_t)particleCount, "curvatureBuffer", BufferUsage::storage);
		}
		ReallocateDensityTexture3d(densityResolution);
		ReallocateOpticalDepthTexture3d(opticalDepthResolution);
	}
	void SphFluid3dGpuSolver::TripleData::ReallocateDensityTexture3d(Uint3 resolution)
	{
		// Limit total voxel count, as gpu memory usage is resolution.x*y*z * 4bytes per texture:
		size_t voxelCount = static_cast<size_t>(resolution.x) * resolution.y * resolution.z;
		constexpr size_t maxVoxelCount = 1 << 24;	// = 2^24 * 4bytes = 64MB as max limit.
		if (voxelCount > maxVoxelCount)
		{
			Uint3 originalResolution = resolution;
			float scale = math::Pow(static_cast<float>(maxVoxelCount) / static_cast<float>(voxelCount), 1.0f / 3.0f);
			resolution = Uint3::Max(Uint3::one, Uint3(Float3::Floor(Float3(resolution) * scale)));
			LOG_WARN("DensityTexture3d resolution {} exceeds maxVoxelCount, clamped to {}.", originalResolution.ToString(), resolution.ToString());
		}

		if (resolution != densityTexture3dResolution)
		{
			densityTexture3dResolution = resolution;
			for (uint32_t i = 0; i < PhysicsTripleBufferState::bufferCount; i++)
				densityTexture3d[i] = Texture3DOwner("densityTexture3d[" + std::to_string(i) + "]", resolution.x, resolution.y, resolution.z, emberCommon::TextureFormats::r32_sfloat, emberCommon::TextureUsage::storageSample);
		}
	}
	void SphFluid3dGpuSolver::TripleData::ReallocateOpticalDepthTexture3d(Uint3 resolution)
	{
		// Limit total voxel count, as gpu memory usage is resolution.x*y*z * 8bytes per texture:
        // Spirv doesnt support rgb16_sfloat, so we use rgba16_sfloat and waste the alpha slot.
		size_t voxelCount = static_cast<size_t>(resolution.x) * resolution.y * resolution.z;
		constexpr size_t maxVoxelCount = 1 << 22;	// = 2^22 * 8bytes = 32MB as max limit.
		if (voxelCount > maxVoxelCount)
		{
		    Uint3 originalResolution = resolution;
			float scale = math::Pow(static_cast<float>(maxVoxelCount) / static_cast<float>(voxelCount), 1.0f / 3.0f);
			resolution = Uint3::Max(Uint3::one, Uint3(Float3::Floor(Float3(resolution) * scale)));
			LOG_WARN("OpticalDepthTexture3d resolution {} exceeds maxVoxelCount, clamped to {}.", originalResolution.ToString(), resolution.ToString());
		}

		if (resolution != opticalDepthTexture3dResolution)
		{
			opticalDepthTexture3dResolution = resolution;
			for (uint32_t i = 0; i < PhysicsTripleBufferState::bufferCount; i++)
			{
				opticalDepthTexture3d[i] = Texture3DOwner("opticalDepthTexture3d[" + std::to_string(i) + "]", resolution.x, resolution.y, resolution.z, emberCommon::TextureFormats::rgba16_sfloat, emberCommon::TextureUsage::storageSample);
				hasOpticalDepthTexture3d[i] = false;
			}
		}
	}



	// ComputeShaders struct:
	SphFluid3dGpuSolver::ComputeShaders::ComputeShaders()
	{
		computeType = ComputeType::physics;
		sessionID = -1;
	}
	void SphFluid3dGpuSolver::ComputeShaders::Init()
	{
		// Retrieve compute shaders:
		resetDataComputeShader = ComputeShaderManager::TryGetComputeShader("resetData3d");
		resetRungeKuttaComputeShader = ComputeShaderManager::TryGetComputeShader("resetRungeKutta3d");
		cellKeysComputeShader = ComputeShaderManager::TryGetComputeShader("cellKeys3d");
		startIndicesResetComputeShader = ComputeShaderManager::TryGetComputeShader("startIndicesReset3d");
		startIndicesComputeShader = ComputeShaderManager::TryGetComputeShader("startIndices3d");
		densityComputeShader = ComputeShaderManager::TryGetComputeShader("density3d");
		normalAndCurvatureComputeShader = ComputeShaderManager::TryGetComputeShader("normalAndCurvature3d");
		forceDensityComputeShader = ComputeShaderManager::TryGetComputeShader("forceDensity3d");
		leapFrogStep1ComputeShader = ComputeShaderManager::TryGetComputeShader("leapFrogStep1_3d");
		leapFrogStep2ComputeShader = ComputeShaderManager::TryGetComputeShader("leapFrogStep2_3d");
		velocityVerletStep1ComputeShader = ComputeShaderManager::TryGetComputeShader("velocityVerletStep1_3d");
		velocityVerletStep2ComputeShader = ComputeShaderManager::TryGetComputeShader("velocityVerletStep2_3d");
		rungeKutta2Step1ComputeShader = ComputeShaderManager::TryGetComputeShader("rungeKutta2Step1_3d");
		rungeKutta2Step2ComputeShader = ComputeShaderManager::TryGetComputeShader("rungeKutta2Step2_3d");
		boundaryCollisionsComputeShader = ComputeShaderManager::TryGetComputeShader("boundaryCollisions3d");
		densityTexture3dComputeShader = ComputeShaderManager::TryGetComputeShader("densityTexture3d");
		opticalDepthTexture3dComputeShader = ComputeShaderManager::TryGetComputeShader("opticalDepthTexture3d");
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetUseHashGridOptimization(bool useHashGridOptimization)
	{
		densityComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
		normalAndCurvatureComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
		forceDensityComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetEffectRadius(float effectRadius)
	{
		cellKeysComputeShader.SetValue("Values", "effectRadius", effectRadius);
		densityComputeShader.SetValue("Values", "effectRadius", effectRadius);
		normalAndCurvatureComputeShader.SetValue("Values", "effectRadius", effectRadius);
		forceDensityComputeShader.SetValue("Values", "effectRadius", effectRadius);
		densityTexture3dComputeShader.SetValue("Values", "effectRadius", effectRadius);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetHashGridSize(int hashGridSize)
	{
		cellKeysComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		densityComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		normalAndCurvatureComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		forceDensityComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		densityTexture3dComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetMass(float mass)
	{
		densityComputeShader.SetValue("Values", "mass", mass);
		normalAndCurvatureComputeShader.SetValue("Values", "mass", mass);
		forceDensityComputeShader.SetValue("Values", "mass", mass);
		densityTexture3dComputeShader.SetValue("Values", "mass", mass);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetViscosity(float viscosity)
	{
		forceDensityComputeShader.SetValue("Values", "viscosity", viscosity);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetSurfaceTension(float surfaceTension)
	{
		forceDensityComputeShader.SetValue("Values", "surfaceTension", surfaceTension);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetTargetDensity(float targetDensity)
	{
		forceDensityComputeShader.SetValue("Values", "targetDensity", targetDensity);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetPressureMultiplier(float pressureMultiplier)
	{
		forceDensityComputeShader.SetValue("Values", "pressureMultiplier", pressureMultiplier);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetNearPressureRatio(float nearPressureRatio)
	{
		forceDensityComputeShader.SetValue("Values", "nearPressureRatio", nearPressureRatio);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetGravity(float gravity)
	{
		forceDensityComputeShader.SetValue("Values", "gravity", gravity);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetMaxVelocity(float maxVelocity)
	{
		leapFrogStep2ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
		velocityVerletStep1ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
		velocityVerletStep2ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
		rungeKutta2Step1ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
		rungeKutta2Step2ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetAttractorRadius(float attractorRadius)
	{
		forceDensityComputeShader.SetValue("Values", "attractorRadius", attractorRadius);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetAttractorStrength(float attractorStrength)
	{
		forceDensityComputeShader.SetValue("Values", "attractorStrength", attractorStrength);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetAttractorState(int attractorState)
	{
		forceDensityComputeShader.SetValue("Values", "attractorState", attractorState);
	}
	void SphFluid3dGpuSolver::ComputeShaders::SetAttractorPoint(const Float3& attractorPoint)
	{
		forceDensityComputeShader.SetValue("Values", "attractorPoint", attractorPoint);
	}




	// Public methods:
	// Ordinary Differential Equation Solvers:
	void SphFluid3dGpuSolver::TimeStep(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		switch (settings.solverType)
		{
		case SolverType::leapFrog:
			TimeStepLeapFrog(dt, settings, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		case SolverType::velocityVerlet:
			TimeStepVelocityVerlet(dt, settings, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		case SolverType::rungeKutta2:
			TimeStepRungeKutta2(dt, settings, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
	void SphFluid3dGpuSolver::TimeStepLeapFrog(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Buffer views:
		BufferView<Float3>& sourcePositionBufferView = tripleData.positionBuffer.GetBufferView(sourceDataIndex);
		BufferView<Float3>& sourceVelocityBufferView = tripleData.velocityBuffer.GetBufferView(sourceDataIndex);
		BufferView<Float3>& tempPositionBufferView = scratchData.tempPositionBuffer.GetBufferView();
		BufferView<Float3>& tempVelocityBufferView = scratchData.tempVelocityBuffer.GetBufferView();
		BufferView<Float3>& destinationPositionBufferView = tripleData.positionBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& destinationVelocityBufferView = tripleData.velocityBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& orderedPositionBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer0.GetBufferView() : tempPositionBufferView;
		BufferView<Float3>& orderedVelocityBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer1.GetBufferView() : tempVelocityBufferView;

		// First Leap Frog step:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		ComputeLeapFrogStep1(computeShaders, dt, sourcePositionBufferView, sourceVelocityBufferView, tempPositionBufferView, tempVelocityBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, tempPositionBufferView, tempVelocityBufferView, settings.fluidBounds, settings.collisionDampening);

		// Build hash grid for second Leap Frog step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBufferView, tempVelocityBufferView, orderedPositionBufferView, orderedVelocityBufferView);
		
		// Second Leap Frog step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBufferView, orderedVelocityBufferView);
		ComputeLeapFrogStep2(computeShaders, dt, scratchData.forceDensityBuffer.GetBufferView(), tripleData.densityBuffer.GetBufferView(destinationDataIndex), orderedPositionBufferView, orderedVelocityBufferView, destinationPositionBufferView, destinationVelocityBufferView);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, destinationPositionBufferView, destinationVelocityBufferView, settings.fluidBounds, settings.collisionDampening);
	}
	void SphFluid3dGpuSolver::TimeStepVelocityVerlet(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Buffer views:
		BufferView<Float3>& sourcePositionBufferView = tripleData.positionBuffer.GetBufferView(sourceDataIndex);
		BufferView<Float3>& sourceVelocityBufferView = tripleData.velocityBuffer.GetBufferView(sourceDataIndex);
		BufferView<Float3>& tempPositionBufferView = scratchData.tempPositionBuffer.GetBufferView();
		BufferView<Float3>& tempVelocityBufferView = scratchData.tempVelocityBuffer.GetBufferView();
		BufferView<Float3>& destinationPositionBufferView = tripleData.positionBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& destinationVelocityBufferView = tripleData.velocityBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& orderedPositionBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer0.GetBufferView() : tempPositionBufferView;
		BufferView<Float3>& orderedVelocityBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer1.GetBufferView() : tempVelocityBufferView;

		// Build hash grid for first Velocity Verlet step:
		BufferView<Float3>& currentPositionBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer0.GetBufferView() : sourcePositionBufferView;
		BufferView<Float3>& currentVelocityBufferView = settings.useHashGridOptimization ? scratchData.tempBuffer1.GetBufferView() : sourceVelocityBufferView;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBufferView, sourceVelocityBufferView, currentPositionBufferView, currentVelocityBufferView);
		
		// First Velocity Verlet step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBufferView, currentVelocityBufferView);
		ComputeVelocityVerletStep1(computeShaders, dt, scratchData.forceDensityBuffer.GetBufferView(), tripleData.densityBuffer.GetBufferView(destinationDataIndex), currentPositionBufferView, currentVelocityBufferView, tempPositionBufferView, tempVelocityBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, tempPositionBufferView, tempVelocityBufferView, settings.fluidBounds, settings.collisionDampening);

		// Build hash grid for second Velocity Verlet step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBufferView, tempVelocityBufferView, orderedPositionBufferView, orderedVelocityBufferView);

		// Second Velocity Verlet step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBufferView, orderedVelocityBufferView);
		ComputeVelocityVerletStep2(computeShaders, dt, scratchData.forceDensityBuffer.GetBufferView(), tripleData.densityBuffer.GetBufferView(destinationDataIndex), orderedPositionBufferView, orderedVelocityBufferView, destinationPositionBufferView, destinationVelocityBufferView);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, destinationPositionBufferView, destinationVelocityBufferView, settings.fluidBounds, settings.collisionDampening);
	}
	void SphFluid3dGpuSolver::TimeStepRungeKutta2(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Scratch data buffer views:
		BufferView<uint32_t>& sortPermutationBufferView = scratchData.sortPermutationBuffer.GetBufferView();
		BufferView<Float3>& forceDensityBufferView = scratchData.forceDensityBuffer.GetBufferView();
		BufferView<Float3>& tempBufferView0 = scratchData.tempBuffer0.GetBufferView();
		BufferView<Float3>& tempBufferView1 = scratchData.tempBuffer1.GetBufferView();
		BufferView<Float3>& tempBufferView2 = scratchData.tempBuffer2.GetBufferView();
		BufferView<Float3>& tempBufferView3 = scratchData.tempBuffer3.GetBufferView();
		BufferView<Float3>& tempBufferView4 = scratchData.tempBuffer4.GetBufferView();
		BufferView<Float3>& tempBufferView5 = scratchData.tempBuffer5.GetBufferView();
		BufferView<Float3>& tempBufferView6 = scratchData.tempBuffer6.GetBufferView();
		BufferView<Float3>& tempBufferView7 = scratchData.tempBuffer7.GetBufferView();
		BufferView<Float3>& kp1BufferView = scratchData.kp1Buffer.GetBufferView();
		BufferView<Float3>& kv1BufferView = scratchData.kv1Buffer.GetBufferView();
		BufferView<Float3>& tempPositionBufferView = scratchData.tempPositionBuffer.GetBufferView();
		BufferView<Float3>& tempVelocityBufferView = scratchData.tempVelocityBuffer.GetBufferView();
		// Triple buffer views:
		BufferView<Float3>& sourcePositionBufferView = tripleData.positionBuffer.GetBufferView(sourceDataIndex);
		BufferView<Float3>& sourceVelocityBufferView = tripleData.velocityBuffer.GetBufferView(sourceDataIndex);
		BufferView<float>& destinationDensityBufferView = tripleData.densityBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& destinationPositionBufferView = tripleData.positionBuffer.GetBufferView(destinationDataIndex);
		BufferView<Float3>& destinationVelocityBufferView = tripleData.velocityBuffer.GetBufferView(destinationDataIndex);

		// Build hash grid for first Runge-Kutta step:
		BufferView<Float3>& currentPositionBufferView = settings.useHashGridOptimization ? tempBufferView0 : sourcePositionBufferView;
		BufferView<Float3>& currentVelocityBufferView = settings.useHashGridOptimization ? tempBufferView1 : sourceVelocityBufferView;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBufferView, sourceVelocityBufferView, currentPositionBufferView, currentVelocityBufferView);

		// First Runge-Kutta step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBufferView, currentVelocityBufferView);
		ComputeRungeKutta2Step1(computeShaders, dt, forceDensityBufferView, destinationDensityBufferView, currentPositionBufferView, currentVelocityBufferView, kp1BufferView, kv1BufferView, tempPositionBufferView, tempVelocityBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions for the intermediate Runge-Kutta state:
		ComputeBoundaryCollisions(computeShaders, tempPositionBufferView, tempVelocityBufferView, settings.fluidBounds, settings.collisionDampening);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Build hash grid for second Runge-Kutta step and align first steps data:
		BufferView<Float3>& secondStepPositionBufferView = settings.useHashGridOptimization ? tempBufferView2 : tempPositionBufferView;
		BufferView<Float3>& secondStepVelocityBufferView = settings.useHashGridOptimization ? tempBufferView3 : tempVelocityBufferView;
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBufferView, tempVelocityBufferView, secondStepPositionBufferView, secondStepVelocityBufferView);
		if (settings.useHashGridOptimization)
		{
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, kp1BufferView, tempBufferView4, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, kv1BufferView, tempBufferView5, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, currentPositionBufferView, tempBufferView6, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, currentVelocityBufferView, tempBufferView7, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
		BufferView<Float3>& secondStepKp1BufferView = settings.useHashGridOptimization ? tempBufferView4 : kp1BufferView;
		BufferView<Float3>& secondStepKv1BufferView = settings.useHashGridOptimization ? tempBufferView5 : kv1BufferView;
		BufferView<Float3>& orderedSourcePositionBufferView = settings.useHashGridOptimization ? tempBufferView6 : sourcePositionBufferView;
		BufferView<Float3>& orderedSourceVelocityBufferView = settings.useHashGridOptimization ? tempBufferView7 : sourceVelocityBufferView;

		// Second Runge-Kutta step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, secondStepPositionBufferView, secondStepVelocityBufferView);
		ComputeRungeKutta2Step2(computeShaders, dt, forceDensityBufferView, destinationDensityBufferView, secondStepKp1BufferView, secondStepKv1BufferView, secondStepVelocityBufferView, orderedSourcePositionBufferView, orderedSourceVelocityBufferView, destinationPositionBufferView, destinationVelocityBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, destinationPositionBufferView, destinationVelocityBufferView, settings.fluidBounds, settings.collisionDampening);
	}



	// Data management:
	void SphFluid3dGpuSolver::ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius, const Float3& initialDistributionPosition)
	{
		int hashGridSize = math::NextPrimeAbove(2 * tripleData.ParticleCount());
		Uint3 threadCount(tripleData.ParticleCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.resetDataComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "hashGridSize", hashGridSize);
		callProperties.SetValue("CallValues", "initialDistributionRadius", initialDistributionRadius);
		callProperties.SetValue("CallValues", "initialDistributionPosition", initialDistributionPosition);
		callProperties.SetBuffer("cellKeyBuffer", scratchData.cellKeyBuffer.GetBuffer());
		callProperties.SetBuffer("startIndexBuffer", scratchData.startIndexBuffer.GetBuffer());
		callProperties.SetBuffer("sortPermutationBuffer", scratchData.sortPermutationBuffer.GetBuffer());
		callProperties.SetBuffer("positionBuffer", tripleData.positionBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("velocityBuffer", tripleData.velocityBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("densityBuffer", tripleData.densityBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("normalBuffer", tripleData.normalBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("curvatureBuffer", tripleData.curvatureBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("forceDensityBuffer", scratchData.forceDensityBuffer.GetBuffer());
		callProperties.SetBuffer("nearDensityBuffer", scratchData.nearDensityBuffer.GetBuffer());
		callProperties.SetBuffer("tempBuffer0", scratchData.tempBuffer0.GetBuffer());
		callProperties.SetBuffer("tempBuffer1", scratchData.tempBuffer1.GetBuffer());
		callProperties.SetBuffer("tempBuffer2", scratchData.tempBuffer2.GetBuffer());
		callProperties.SetBuffer("tempBuffer3", scratchData.tempBuffer3.GetBuffer());
		callProperties.SetBuffer("tempBuffer4", scratchData.tempBuffer4.GetBuffer());
		callProperties.SetBuffer("tempBuffer5", scratchData.tempBuffer5.GetBuffer());
		callProperties.SetBuffer("tempBuffer6", scratchData.tempBuffer6.GetBuffer());
		callProperties.SetBuffer("tempBuffer7", scratchData.tempBuffer7.GetBuffer());

		CallProperties rungeKuttaCallProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.resetRungeKuttaComputeShader, threadCount, computeShaders.sessionID);
		rungeKuttaCallProperties.SetBuffer("kp1Buffer", scratchData.kp1Buffer.GetBuffer());
		rungeKuttaCallProperties.SetBuffer("kv1Buffer", scratchData.kv1Buffer.GetBuffer());
		rungeKuttaCallProperties.SetBuffer("tempPositionBuffer", scratchData.tempPositionBuffer.GetBuffer());
		rungeKuttaCallProperties.SetBuffer("tempVelocityBuffer", scratchData.tempVelocityBuffer.GetBuffer());
	}
	// Field computations:
	void SphFluid3dGpuSolver::ComputeCellKeys(ComputeShaders& computeShaders, const BufferView<uint32_t>& cellKeyBufferView, const BufferView<Float3>& positionBufferView)
	{
		Uint3 threadCount(cellKeyBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.cellKeysComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeStartIndices(ComputeShaders& computeShaders, const BufferView<uint32_t>& startIndexBufferView, const BufferView<uint32_t>& cellKeyBufferView)
	{
		// Reset start index buffer:
		{
			Uint3 threadCount(startIndexBufferView.GetCount(), 1, 1);	// reset all possible start indices.
			CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.startIndicesResetComputeShader, threadCount, computeShaders.sessionID);
			callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
		}
		// Compute start indices:
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		{
			Uint3 threadCount(cellKeyBufferView.GetCount(), 1, 1);	// start indices only needed for each particle.
			CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.startIndicesComputeShader, threadCount, computeShaders.sessionID);
			callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
			callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
		}
	}
	void SphFluid3dGpuSolver::ComputeDensities(ComputeShaders& computeShaders, const BufferView<float>& densityBufferView, const BufferView<float>& nearDensityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<uint32_t>& startIndexBufferView, const BufferView<uint32_t>& cellKeyBufferView)
	{
		Uint3 threadCount(densityBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, const BufferView<Float3>& normalBufferView, const BufferView<float>& curvatureBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<uint32_t>& startIndexBufferView, const BufferView<uint32_t>& cellKeyBufferView)
	{
		Uint3 threadCount(normalBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.normalAndCurvatureComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("normalBuffer", normalBufferView.GetBuffer());
		callProperties.SetBuffer("curvatureBuffer", curvatureBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeForceDensities(ComputeShaders& computeShaders, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<float>& nearDensityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView, const BufferView<Float3>& normalBufferView, const BufferView<float>& curvatureBufferView, const BufferView<uint32_t>& startIndexBufferView, const BufferView<uint32_t>& cellKeyBufferView)
	{
		Uint3 threadCount(forceDensityBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.forceDensityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
		callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBufferView.GetBuffer());
		callProperties.SetBuffer("normalBuffer", normalBufferView.GetBuffer());
		callProperties.SetBuffer("curvatureBuffer", curvatureBufferView.GetBuffer());
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeLeapFrogStep1(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& sourcePositionBufferView, const BufferView<Float3>& sourceVelocityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBufferView.GetBuffer());
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeLeapFrogStep2(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& sourcePositionBufferView, const BufferView<Float3>& sourceVelocityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBufferView.GetBuffer());
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeVelocityVerletStep1(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& sourcePositionBufferView, const BufferView<Float3>& sourceVelocityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBufferView.GetBuffer());
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeVelocityVerletStep2(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& sourcePositionBufferView, const BufferView<Float3>& sourceVelocityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBufferView.GetBuffer());
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeRungeKutta2Step1(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView, const BufferView<Float3>& kp1BufferView, const BufferView<Float3>& kv1BufferView, const BufferView<Float3>& tempPositionBufferView, const BufferView<Float3>& tempVelocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
		callProperties.SetBuffer("kp1Buffer", kp1BufferView.GetBuffer());
		callProperties.SetBuffer("kv1Buffer", kv1BufferView.GetBuffer());
		callProperties.SetBuffer("tempPositionBuffer", tempPositionBufferView.GetBuffer());
		callProperties.SetBuffer("tempVelocityBuffer", tempVelocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeRungeKutta2Step2(ComputeShaders& computeShaders, float dt, const BufferView<Float3>& forceDensityBufferView, const BufferView<float>& densityBufferView, const BufferView<Float3>& kp1BufferView, const BufferView<Float3>& kv1BufferView, const BufferView<Float3>& tempVelocityBufferView, const BufferView<Float3>& sourcePositionBufferView, const BufferView<Float3>& sourceVelocityBufferView, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBufferView.GetBuffer());
		callProperties.SetBuffer("densityBuffer", densityBufferView.GetBuffer());
		callProperties.SetBuffer("kp1Buffer", kp1BufferView.GetBuffer());
		callProperties.SetBuffer("kv1Buffer", kv1BufferView.GetBuffer());
		callProperties.SetBuffer("tempVelocityBuffer", tempVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBufferView.GetBuffer());
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}
	void SphFluid3dGpuSolver::ComputeBoundaryCollisions(ComputeShaders& computeShaders, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView, const RotatedBounds& fluidBounds, float collisionDampening)
	{
		Uint3 threadCount(positionBufferView.GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.boundaryCollisionsComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "boundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "boundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "collisionDampening", collisionDampening);
		callProperties.SetValue("CallValues", "rotation", fluidBounds.GetRotation4x4());
		callProperties.SetValue("CallValues", "inverseRotation", fluidBounds.GetRotation4x4().Inverse());
		callProperties.SetBuffer("positionBuffer", positionBufferView.GetBuffer());
		callProperties.SetBuffer("velocityBuffer", velocityBufferView.GetBuffer());
	}

	void SphFluid3dGpuSolver::ComputeDensityTexture3d(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex)
	{
        // Reference to needed buffers:
		BufferView<uint32_t>& cellKeyBufferView = scratchData.cellKeyBuffer.GetBufferView();
		BufferView<uint32_t>& startIndexBufferView = scratchData.startIndexBuffer.GetBufferView();
		BufferView<uint32_t>& sortPermutationBufferView = scratchData.sortPermutationBuffer.GetBufferView();
		BufferView<Float3>& positionBufferView = tripleData.positionBuffer.GetBufferView(dataIndex);
		BufferView<Float3>& sortedPositionBufferView = scratchData.tempBuffer0.GetBufferView();
		Texture3d densityTexture = tripleData.densityTexture3d[dataIndex].GetTexture();
		const RotatedBounds& fluidBounds = tripleData.fluidBounds[dataIndex];

		// Build hash grid:
		ComputeCellKeys(computeShaders, cellKeyBufferView, positionBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBufferView, sortPermutationBufferView, computeShaders.sessionID);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeStartIndices(computeShaders, startIndexBufferView, cellKeyBufferView);
		GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, positionBufferView, sortedPositionBufferView, computeShaders.sessionID);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

        // Compute density texture3d:
		Uint3 threadCount(densityTexture.GetWidth(), densityTexture.GetHeight(), densityTexture.GetDepth());
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityTexture3dComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "particleCount", (int)positionBufferView.GetCount());
		callProperties.SetValue("CallValues", "boundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "boundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "boundsRotation", fluidBounds.GetRotation4x4());
		callProperties.SetTexture("densityTexture", densityTexture);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBufferView.GetBuffer());
		callProperties.SetBuffer("startIndexBuffer", startIndexBufferView.GetBuffer());
		callProperties.SetBuffer("positionBuffer", sortedPositionBufferView.GetBuffer());
	}

	void SphFluid3dGpuSolver::ComputeOpticalDepthTexture3d(ComputeShaders& computeShaders, TripleData& tripleData, uint32_t dataIndex)
	{
		Texture3d densityTexture = tripleData.densityTexture3d[dataIndex].GetTexture();
		Texture3d opticalDepthTexture = tripleData.opticalDepthTexture3d[dataIndex].GetTexture();
		const RotatedBounds& fluidBounds = tripleData.fluidBounds[dataIndex];
		const RotatedBounds& lightBounds = tripleData.opticalDepthBounds[dataIndex];

		Uint3 threadCount(opticalDepthTexture.GetWidth(), opticalDepthTexture.GetHeight(), 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.opticalDepthTexture3dComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "lightBoundsMin", lightBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "lightBoundsMax", lightBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "lightToSimulationRotation", lightBounds.GetRotation4x4());
		callProperties.SetValue("CallValues", "fluidBoundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "fluidBoundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "simulationToFluidRotation", fluidBounds.GetRotation4x4().Inverse());
		callProperties.SetValue("CallValues", "extinction", tripleData.extinctionCoefficients[dataIndex]);
		callProperties.SetValue("CallValues", "opticalDepthTextureDepth", static_cast<int>(opticalDepthTexture.GetDepth()));
		callProperties.SetTexture("densityTexture", densityTexture);
		callProperties.SetTexture("opticalDepthTexture", opticalDepthTexture);
	}


	// Private methods:
	void SphFluid3dGpuSolver::BuildHashGrid(const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, BufferView<Float3>& positionBufferView, BufferView<Float3>& velocityBufferView, BufferView<Float3>& orderedPositionBufferView, BufferView<Float3>& orderedVelocityBufferView)
	{
		BufferView<uint32_t>& cellKeyBufferView = scratchData.cellKeyBuffer.GetBufferView();
		BufferView<uint32_t>& startIndexBufferView = scratchData.startIndexBuffer.GetBufferView();
		BufferView<uint32_t>& sortPermutationBufferView = scratchData.sortPermutationBuffer.GetBufferView();

		// Scratch buffers are reused across force evaluations and simulation substeps:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		if (settings.useHashGridOptimization)
		{
			ComputeCellKeys(computeShaders, cellKeyBufferView, positionBufferView);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBufferView, sortPermutationBufferView, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			ComputeStartIndices(computeShaders, startIndexBufferView, cellKeyBufferView);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, positionBufferView, orderedPositionBufferView, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBufferView, velocityBufferView, orderedVelocityBufferView, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
	}
	void SphFluid3dGpuSolver::ComputeNeighborFields(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, const BufferView<Float3>& positionBufferView, const BufferView<Float3>& velocityBufferView)
	{
		const BufferView<uint32_t>& cellKeyBufferView = scratchData.cellKeyBuffer.GetBufferView();
		const BufferView<uint32_t>& startIndexBufferView = scratchData.startIndexBuffer.GetBufferView();
		const BufferView<float>& densityBufferView = tripleData.densityBuffer.GetBufferView(dataIndex);
		const BufferView<Float3>& normalBufferView = tripleData.normalBuffer.GetBufferView(dataIndex);
		const BufferView<float>& curvatureBufferView = tripleData.curvatureBuffer.GetBufferView(dataIndex);

		ComputeDensities(computeShaders, densityBufferView, scratchData.nearDensityBuffer.GetBufferView(), positionBufferView, startIndexBufferView, cellKeyBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeNormalsAndCurvatures(computeShaders, normalBufferView, curvatureBufferView, densityBufferView, positionBufferView, startIndexBufferView, cellKeyBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeForceDensities(computeShaders, scratchData.forceDensityBuffer.GetBufferView(), densityBufferView, scratchData.nearDensityBuffer.GetBufferView(), positionBufferView, velocityBufferView, normalBufferView, curvatureBufferView, startIndexBufferView, cellKeyBufferView);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
	}
}