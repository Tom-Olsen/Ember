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
			cellKeyBuffer = BufferTypedResource<uint32_t>((uint32_t)particleCount, "cellKeyBuffer", BufferUsage::storage);
			startIndexBuffer = BufferTypedResource<uint32_t>((uint32_t)hashGridSize, "startIndexBuffer", BufferUsage::storage);
			sortPermutationBuffer = BufferTypedResource<uint32_t>((uint32_t)particleCount, "sortPermutationBuffer", BufferUsage::storage);
			forceDensityBuffer = BufferTypedResource<Float3>((uint32_t)particleCount, "forceDensityBuffer", BufferUsage::storage);
			nearDensityBuffer = BufferTypedResource<float>((uint32_t)particleCount, "nearDensityBuffer", BufferUsage::storage);
			tempBuffer0 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer0", BufferUsage::storage);
			tempBuffer1 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer1", BufferUsage::storage);
			tempBuffer2 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer2", BufferUsage::storage);
			tempBuffer3 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer3", BufferUsage::storage);
			tempBuffer4 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer4", BufferUsage::storage);
			tempBuffer5 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer5", BufferUsage::storage);
			tempBuffer6 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer6", BufferUsage::storage);
			tempBuffer7 = BufferTypedResource<Float3>((uint32_t)particleCount, "tempBuffer7", BufferUsage::storage);
			kp1Buffer = BufferTypedResource<Float3>((uint32_t)particleCount, "kp1Buffer", BufferUsage::storage);
			kv1Buffer = BufferTypedResource<Float3>((uint32_t)particleCount, "kv1Buffer", BufferUsage::storage);
			tempPositionBuffer = BufferTypedResource<Float3>((uint32_t)particleCount, "tempPositionBuffer", BufferUsage::storage);
			tempVelocityBuffer = BufferTypedResource<Float3>((uint32_t)particleCount, "tempVelocityBuffer", BufferUsage::storage);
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
			positionBuffer = TripleBufferResource<Float3>((uint32_t)particleCount, "positionBuffer", BufferUsage::storage);
			velocityBuffer = TripleBufferResource<Float3>((uint32_t)particleCount, "velocityBuffer", BufferUsage::storage);
			densityBuffer = TripleBufferResource<float>((uint32_t)particleCount, "densityBuffer", BufferUsage::storage);
			normalBuffer = TripleBufferResource<Float3>((uint32_t)particleCount, "normalBuffer", BufferUsage::storage);
			curvatureBuffer = TripleBufferResource<float>((uint32_t)particleCount, "curvatureBuffer", BufferUsage::storage);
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
				densityTexture3d[i] = Texture3dResource("densityTexture3d[" + std::to_string(i) + "]", resolution.x, resolution.y, resolution.z, emberCommon::TextureFormats::r32_sfloat, emberCommon::TextureUsage::storageSample);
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
				opticalDepthTexture3d[i] = Texture3dResource("opticalDepthTexture3d[" + std::to_string(i) + "]", resolution.x, resolution.y, resolution.z, emberCommon::TextureFormats::rgba16_sfloat, emberCommon::TextureUsage::storageSample);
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
		// Buffers:
		BufferTyped<Float3> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float3> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float3> tempPositionBuffer = scratchData.tempPositionBuffer;
		BufferTyped<Float3> tempVelocityBuffer = scratchData.tempVelocityBuffer;
		BufferTyped<Float3> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> orderedPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : tempPositionBuffer;
		BufferTyped<Float3> orderedVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : tempVelocityBuffer;

		// First Leap Frog step:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		ComputeLeapFrogStep1(computeShaders, dt, sourcePositionBuffer, sourceVelocityBuffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, tempPositionBuffer, tempVelocityBuffer, settings.fluidBounds, settings.collisionDampening);

		// Build hash grid for second Leap Frog step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, orderedPositionBuffer, orderedVelocityBuffer);
		
		// Second Leap Frog step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBuffer, orderedVelocityBuffer);
		ComputeLeapFrogStep2(computeShaders, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), orderedPositionBuffer, orderedVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, destinationPositionBuffer, destinationVelocityBuffer, settings.fluidBounds, settings.collisionDampening);
	}
	void SphFluid3dGpuSolver::TimeStepVelocityVerlet(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Buffers:
		BufferTyped<Float3> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float3> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float3> tempPositionBuffer = scratchData.tempPositionBuffer;
		BufferTyped<Float3> tempVelocityBuffer = scratchData.tempVelocityBuffer;
		BufferTyped<Float3> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> orderedPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : tempPositionBuffer;
		BufferTyped<Float3> orderedVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : tempVelocityBuffer;

		// Build hash grid for first Velocity Verlet step:
		BufferTyped<Float3> currentPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : sourcePositionBuffer;
		BufferTyped<Float3> currentVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : sourceVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBuffer, sourceVelocityBuffer, currentPositionBuffer, currentVelocityBuffer);
		
		// First Velocity Verlet step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBuffer, currentVelocityBuffer);
		ComputeVelocityVerletStep1(computeShaders, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), currentPositionBuffer, currentVelocityBuffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, tempPositionBuffer, tempVelocityBuffer, settings.fluidBounds, settings.collisionDampening);

		// Build hash grid for second Velocity Verlet step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, orderedPositionBuffer, orderedVelocityBuffer);

		// Second Velocity Verlet step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBuffer, orderedVelocityBuffer);
		ComputeVelocityVerletStep2(computeShaders, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), orderedPositionBuffer, orderedVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, destinationPositionBuffer, destinationVelocityBuffer, settings.fluidBounds, settings.collisionDampening);
	}
	void SphFluid3dGpuSolver::TimeStepRungeKutta2(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Scratch data buffers:
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;
		BufferTyped<Float3> forceDensityBuffer = scratchData.forceDensityBuffer;
		BufferTyped<Float3> tempBuffer0 = scratchData.tempBuffer0;
		BufferTyped<Float3> tempBuffer1 = scratchData.tempBuffer1;
		BufferTyped<Float3> tempBuffer2 = scratchData.tempBuffer2;
		BufferTyped<Float3> tempBuffer3 = scratchData.tempBuffer3;
		BufferTyped<Float3> tempBuffer4 = scratchData.tempBuffer4;
		BufferTyped<Float3> tempBuffer5 = scratchData.tempBuffer5;
		BufferTyped<Float3> tempBuffer6 = scratchData.tempBuffer6;
		BufferTyped<Float3> tempBuffer7 = scratchData.tempBuffer7;
		BufferTyped<Float3> kp1Buffer = scratchData.kp1Buffer;
		BufferTyped<Float3> kv1Buffer = scratchData.kv1Buffer;
		BufferTyped<Float3> tempPositionBuffer = scratchData.tempPositionBuffer;
		BufferTyped<Float3> tempVelocityBuffer = scratchData.tempVelocityBuffer;
		// Triple buffers:
		BufferTyped<Float3> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float3> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<float> destinationDensityBuffer = tripleData.densityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float3> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);

		// Build hash grid for first Runge-Kutta step:
		BufferTyped<Float3> currentPositionBuffer = settings.useHashGridOptimization ? tempBuffer0 : sourcePositionBuffer;
		BufferTyped<Float3> currentVelocityBuffer = settings.useHashGridOptimization ? tempBuffer1 : sourceVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBuffer, sourceVelocityBuffer, currentPositionBuffer, currentVelocityBuffer);

		// First Runge-Kutta step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBuffer, currentVelocityBuffer);
		ComputeRungeKutta2Step1(computeShaders, dt, forceDensityBuffer, destinationDensityBuffer, currentPositionBuffer, currentVelocityBuffer, kp1Buffer, kv1Buffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions for the intermediate Runge-Kutta state:
		ComputeBoundaryCollisions(computeShaders, tempPositionBuffer, tempVelocityBuffer, settings.fluidBounds, settings.collisionDampening);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Build hash grid for second Runge-Kutta step and align first steps data:
		BufferTyped<Float3> secondStepPositionBuffer = settings.useHashGridOptimization ? tempBuffer2 : tempPositionBuffer;
		BufferTyped<Float3> secondStepVelocityBuffer = settings.useHashGridOptimization ? tempBuffer3 : tempVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, secondStepPositionBuffer, secondStepVelocityBuffer);
		if (settings.useHashGridOptimization)
		{
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kp1Buffer, tempBuffer4, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kv1Buffer, tempBuffer5, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentPositionBuffer, tempBuffer6, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentVelocityBuffer, tempBuffer7, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
		BufferTyped<Float3> secondStepKp1Buffer = settings.useHashGridOptimization ? tempBuffer4 : kp1Buffer;
		BufferTyped<Float3> secondStepKv1Buffer = settings.useHashGridOptimization ? tempBuffer5 : kv1Buffer;
		BufferTyped<Float3> orderedSourcePositionBuffer = settings.useHashGridOptimization ? tempBuffer6 : sourcePositionBuffer;
		BufferTyped<Float3> orderedSourceVelocityBuffer = settings.useHashGridOptimization ? tempBuffer7 : sourceVelocityBuffer;

		// Second Runge-Kutta step:
		ComputeNeighborFields(computeShaders, scratchData, tripleData, destinationDataIndex, secondStepPositionBuffer, secondStepVelocityBuffer);
		ComputeRungeKutta2Step2(computeShaders, dt, forceDensityBuffer, destinationDensityBuffer, secondStepKp1Buffer, secondStepKv1Buffer, secondStepVelocityBuffer, orderedSourcePositionBuffer, orderedSourceVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, destinationPositionBuffer, destinationVelocityBuffer, settings.fluidBounds, settings.collisionDampening);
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
		callProperties.SetBuffer("cellKeyBuffer", scratchData.cellKeyBuffer);
		callProperties.SetBuffer("startIndexBuffer", scratchData.startIndexBuffer);
		callProperties.SetBuffer("sortPermutationBuffer", scratchData.sortPermutationBuffer);
		callProperties.SetBuffer("positionBuffer", tripleData.positionBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("velocityBuffer", tripleData.velocityBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("densityBuffer", tripleData.densityBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("normalBuffer", tripleData.normalBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("curvatureBuffer", tripleData.curvatureBuffer.GetBuffer(dataIndex));
		callProperties.SetBuffer("forceDensityBuffer", scratchData.forceDensityBuffer);
		callProperties.SetBuffer("nearDensityBuffer", scratchData.nearDensityBuffer);
		callProperties.SetBuffer("tempBuffer0", scratchData.tempBuffer0);
		callProperties.SetBuffer("tempBuffer1", scratchData.tempBuffer1);
		callProperties.SetBuffer("tempBuffer2", scratchData.tempBuffer2);
		callProperties.SetBuffer("tempBuffer3", scratchData.tempBuffer3);
		callProperties.SetBuffer("tempBuffer4", scratchData.tempBuffer4);
		callProperties.SetBuffer("tempBuffer5", scratchData.tempBuffer5);
		callProperties.SetBuffer("tempBuffer6", scratchData.tempBuffer6);
		callProperties.SetBuffer("tempBuffer7", scratchData.tempBuffer7);

		CallProperties rungeKuttaCallProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.resetRungeKuttaComputeShader, threadCount, computeShaders.sessionID);
		rungeKuttaCallProperties.SetBuffer("kp1Buffer", scratchData.kp1Buffer);
		rungeKuttaCallProperties.SetBuffer("kv1Buffer", scratchData.kv1Buffer);
		rungeKuttaCallProperties.SetBuffer("tempPositionBuffer", scratchData.tempPositionBuffer);
		rungeKuttaCallProperties.SetBuffer("tempVelocityBuffer", scratchData.tempVelocityBuffer);
	}
	// Field computations:
	void SphFluid3dGpuSolver::ComputeCellKeys(ComputeShaders& computeShaders, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float3> positionBuffer)
	{
		Uint3 threadCount(cellKeyBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.cellKeysComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
	}
	void SphFluid3dGpuSolver::ComputeStartIndices(ComputeShaders& computeShaders, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		// Reset start index buffer:
		{
			Uint3 threadCount(startIndexBuffer->GetCount(), 1, 1);	// reset all possible start indices.
			CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.startIndicesResetComputeShader, threadCount, computeShaders.sessionID);
			callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		}
		// Compute start indices:
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		{
			Uint3 threadCount(cellKeyBuffer->GetCount(), 1, 1);	// start indices only needed for each particle.
			CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.startIndicesComputeShader, threadCount, computeShaders.sessionID);
			callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
			callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		}
	}
	void SphFluid3dGpuSolver::ComputeDensities(ComputeShaders& computeShaders, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(densityBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
	}
	void SphFluid3dGpuSolver::ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, BufferTyped<Float3> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(normalBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.normalAndCurvatureComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("normalBuffer", normalBuffer);
		callProperties.SetBuffer("curvatureBuffer", curvatureBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
	}
	void SphFluid3dGpuSolver::ComputeForceDensities(ComputeShaders& computeShaders, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(forceDensityBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.forceDensityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBuffer);
		callProperties.SetBuffer("normalBuffer", normalBuffer);
		callProperties.SetBuffer("curvatureBuffer", curvatureBuffer);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeLeapFrogStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeLeapFrogStep2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeVelocityVerletStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeVelocityVerletStep2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeRungeKutta2Step1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> kp1Buffer, BufferTyped<Float3> kv1Buffer, BufferTyped<Float3> tempPositionBuffer, BufferTyped<Float3> tempVelocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
		callProperties.SetBuffer("kp1Buffer", kp1Buffer);
		callProperties.SetBuffer("kv1Buffer", kv1Buffer);
		callProperties.SetBuffer("tempPositionBuffer", tempPositionBuffer);
		callProperties.SetBuffer("tempVelocityBuffer", tempVelocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeRungeKutta2Step2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> kp1Buffer, BufferTyped<Float3> kv1Buffer, BufferTyped<Float3> tempVelocityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("kp1Buffer", kp1Buffer);
		callProperties.SetBuffer("kv1Buffer", kv1Buffer);
		callProperties.SetBuffer("tempVelocityBuffer", tempVelocityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid3dGpuSolver::ComputeBoundaryCollisions(ComputeShaders& computeShaders, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, const RotatedBounds& fluidBounds, float collisionDampening)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.boundaryCollisionsComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "boundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "boundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "collisionDampening", collisionDampening);
		callProperties.SetValue("CallValues", "rotation", fluidBounds.GetRotation4x4());
		callProperties.SetValue("CallValues", "inverseRotation", fluidBounds.GetRotation4x4().Inverse());
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}

	void SphFluid3dGpuSolver::ComputeDensityTexture3d(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex)
	{
        // Reference to needed buffers:
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;
		BufferTyped<Float3> positionBuffer = tripleData.positionBuffer.GetBuffer(dataIndex);
		BufferTyped<Float3> sortedPositionBuffer = scratchData.tempBuffer0;
		Texture3d densityTexture = tripleData.densityTexture3d[dataIndex];
		const RotatedBounds& fluidBounds = tripleData.fluidBounds[dataIndex];

		// Build hash grid:
		ComputeCellKeys(computeShaders, cellKeyBuffer, positionBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBuffer, sortPermutationBuffer, computeShaders.sessionID);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeStartIndices(computeShaders, startIndexBuffer, cellKeyBuffer);
		GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, positionBuffer, sortedPositionBuffer, computeShaders.sessionID);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

        // Compute density texture3d:
		Uint3 threadCount(densityTexture->GetWidth(), densityTexture->GetHeight(), densityTexture->GetDepth());
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityTexture3dComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "particleCount", (int)positionBuffer->GetCount());
		callProperties.SetValue("CallValues", "boundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "boundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "boundsRotation", fluidBounds.GetRotation4x4());
		callProperties.SetTexture("densityTexture", densityTexture);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("positionBuffer", sortedPositionBuffer);
	}

	void SphFluid3dGpuSolver::ComputeOpticalDepthTexture3d(ComputeShaders& computeShaders, TripleData& tripleData, uint32_t dataIndex)
	{
		Texture3d densityTexture = tripleData.densityTexture3d[dataIndex];
		Texture3d opticalDepthTexture = tripleData.opticalDepthTexture3d[dataIndex];
		const RotatedBounds& fluidBounds = tripleData.fluidBounds[dataIndex];
		const RotatedBounds& lightBounds = tripleData.opticalDepthBounds[dataIndex];

		Uint3 threadCount(opticalDepthTexture->GetWidth(), opticalDepthTexture->GetHeight(), 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.opticalDepthTexture3dComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "lightBoundsMin", lightBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "lightBoundsMax", lightBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "lightToSimulationRotation", lightBounds.GetRotation4x4());
		callProperties.SetValue("CallValues", "fluidBoundsMin", fluidBounds.localBounds.GetMin());
		callProperties.SetValue("CallValues", "fluidBoundsMax", fluidBounds.localBounds.GetMax());
		callProperties.SetValue("CallValues", "simulationToFluidRotation", fluidBounds.GetRotation4x4().Inverse());
		callProperties.SetValue("CallValues", "extinction", tripleData.extinctionCoefficients[dataIndex]);
		callProperties.SetValue("CallValues", "opticalDepthTextureDepth", static_cast<int>(opticalDepthTexture->GetDepth()));
		callProperties.SetTexture("densityTexture", densityTexture);
		callProperties.SetTexture("opticalDepthTexture", opticalDepthTexture);
	}


	// Private methods:
	void SphFluid3dGpuSolver::BuildHashGrid(const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> orderedPositionBuffer, BufferTyped<Float3> orderedVelocityBuffer)
	{
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;

		// Scratch buffers are reused across force evaluations and simulation substeps:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		if (settings.useHashGridOptimization)
		{
			ComputeCellKeys(computeShaders, cellKeyBuffer, positionBuffer);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBuffer, sortPermutationBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			ComputeStartIndices(computeShaders, startIndexBuffer, cellKeyBuffer);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, positionBuffer, orderedPositionBuffer, computeShaders.sessionID);
			GpuSort<Float3>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, velocityBuffer, orderedVelocityBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
	}
	void SphFluid3dGpuSolver::ComputeNeighborFields(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer)
	{
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<float> densityBuffer = tripleData.densityBuffer.GetBuffer(dataIndex);
		BufferTyped<Float3> normalBuffer = tripleData.normalBuffer.GetBuffer(dataIndex);
		BufferTyped<float> curvatureBuffer = tripleData.curvatureBuffer.GetBuffer(dataIndex);

		ComputeDensities(computeShaders, densityBuffer, scratchData.nearDensityBuffer, positionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeNormalsAndCurvatures(computeShaders, normalBuffer, curvatureBuffer, densityBuffer, positionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeForceDensities(computeShaders, scratchData.forceDensityBuffer, densityBuffer, scratchData.nearDensityBuffer, positionBuffer, velocityBuffer, normalBuffer, curvatureBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
	}
}