#include "sphFluid2dGpuSolver.h"
#include "logger.h"



namespace fluidDynamics
{
	// ScratchData struct:
	int SphFluid2dGpuSolver::ScratchData::ParticleCount()
	{
		return forceDensityBuffer.IsValid() ? forceDensityBuffer.GetCount() : 0;
	}
	void SphFluid2dGpuSolver::ScratchData::Reallocate(int particleCount)
	{
		int hashGridSize = math::NextPrimeAbove(2 * particleCount);

		if (particleCount != ParticleCount())
		{
			// Reallocate:
			cellKeyBuffer = BufferTypedResource<uint32_t>((uint32_t)particleCount, "cellKeyBuffer", BufferUsage::storage);
			startIndexBuffer = BufferTypedResource<uint32_t>((uint32_t)hashGridSize, "startIndexBuffer", BufferUsage::storage);
			sortPermutationBuffer = BufferTypedResource<uint32_t>((uint32_t)particleCount, "sortPermutationBuffer", BufferUsage::storage);
			forceDensityBuffer = BufferTypedResource<Float2>((uint32_t)particleCount, "forceDensityBuffer", BufferUsage::storage);
			nearDensityBuffer = BufferTypedResource<float>((uint32_t)particleCount, "nearDensityBuffer", BufferUsage::storage);
			tempBuffer0 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer0", BufferUsage::storage);
			tempBuffer1 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer1", BufferUsage::storage);
			tempBuffer2 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer2", BufferUsage::storage);
			tempBuffer3 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer3", BufferUsage::storage);
			tempBuffer4 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer4", BufferUsage::storage);
			tempBuffer5 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer5", BufferUsage::storage);
			tempBuffer6 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer6", BufferUsage::storage);
			tempBuffer7 = BufferTypedResource<Float2>((uint32_t)particleCount, "tempBuffer7", BufferUsage::storage);
			kp1Buffer = BufferTypedResource<Float2>((uint32_t)particleCount, "kp1Buffer", BufferUsage::storage);
			kv1Buffer = BufferTypedResource<Float2>((uint32_t)particleCount, "kv1Buffer", BufferUsage::storage);
			tempPositionBuffer = BufferTypedResource<Float2>((uint32_t)particleCount, "tempPositionBuffer", BufferUsage::storage);
			tempVelocityBuffer = BufferTypedResource<Float2>((uint32_t)particleCount, "tempVelocityBuffer", BufferUsage::storage);
		}
	}



	// TripleData struct:
	int SphFluid2dGpuSolver::TripleData::ParticleCount()
	{
		return positionBuffer.IsValid() ? positionBuffer.GetCount() : 0;
	}
	void SphFluid2dGpuSolver::TripleData::Reallocate(int particleCount)
	{
		if (particleCount != ParticleCount())
		{
			positionBuffer = TripleBufferResource<Float2>((uint32_t)particleCount, "positionBuffer", BufferUsage::storage);
			velocityBuffer = TripleBufferResource<Float2>((uint32_t)particleCount, "velocityBuffer", BufferUsage::storage);
			densityBuffer = TripleBufferResource<float>((uint32_t)particleCount, "densityBuffer", BufferUsage::storage);
			normalBuffer = TripleBufferResource<Float2>((uint32_t)particleCount, "normalBuffer", BufferUsage::storage);
			curvatureBuffer = TripleBufferResource<float>((uint32_t)particleCount, "curvatureBuffer", BufferUsage::storage);
		}
	}



	// ComputeShaders struct:
	SphFluid2dGpuSolver::ComputeShaders::ComputeShaders()
	{
		computeType = ComputeType::physics;
		sessionID = -1;
	}
	void SphFluid2dGpuSolver::ComputeShaders::Init()
	{
		// Retrieve compute shaders:
		resetDataComputeShader = ComputeShaderManager::TryGetComputeShader("resetData2d");
		resetRungeKuttaComputeShader = ComputeShaderManager::TryGetComputeShader("resetRungeKutta2d");
		cellKeysComputeShader = ComputeShaderManager::TryGetComputeShader("cellKeys2d");
		startIndicesResetComputeShader = ComputeShaderManager::TryGetComputeShader("startIndicesReset2d");
		startIndicesComputeShader = ComputeShaderManager::TryGetComputeShader("startIndices2d");
		densityComputeShader = ComputeShaderManager::TryGetComputeShader("density2d");
		normalAndCurvatureComputeShader = ComputeShaderManager::TryGetComputeShader("normalAndCurvature2d");
		forceDensityComputeShader = ComputeShaderManager::TryGetComputeShader("forceDensity2d");
		rungeKutta2Step1ComputeShader = ComputeShaderManager::TryGetComputeShader("rungeKutta2Step1_2d");
		rungeKutta2Step2ComputeShader = ComputeShaderManager::TryGetComputeShader("rungeKutta2Step2_2d");
		boundaryCollisionsComputeShader = ComputeShaderManager::TryGetComputeShader("boundaryCollisions2d");
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetUseHashGridOptimization(bool useHashGridOptimization)
	{
		densityComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
		normalAndCurvatureComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
		forceDensityComputeShader.SetValue("Values", "useHashGridOptimization", (int)useHashGridOptimization);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetEffectRadius(float effectRadius)
	{
		cellKeysComputeShader.SetValue("Values", "effectRadius", effectRadius);
		densityComputeShader.SetValue("Values", "effectRadius", effectRadius);
		normalAndCurvatureComputeShader.SetValue("Values", "effectRadius", effectRadius);
		forceDensityComputeShader.SetValue("Values", "effectRadius", effectRadius);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetHashGridSize(int hashGridSize)
	{
		cellKeysComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		densityComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		normalAndCurvatureComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
		forceDensityComputeShader.SetValue("Values", "hashGridSize", hashGridSize);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetMass(float mass)
	{
		densityComputeShader.SetValue("Values", "mass", mass);
		normalAndCurvatureComputeShader.SetValue("Values", "mass", mass);
		forceDensityComputeShader.SetValue("Values", "mass", mass);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetViscosity(float viscosity)
	{
		forceDensityComputeShader.SetValue("Values", "viscosity", viscosity);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetSurfaceTension(float surfaceTension)
	{
		forceDensityComputeShader.SetValue("Values", "surfaceTension", surfaceTension);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetCollisionDampening(float collisionDampening)
	{
		boundaryCollisionsComputeShader.SetValue("Values", "collisionDampening", collisionDampening);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetTargetDensity(float targetDensity)
	{
		forceDensityComputeShader.SetValue("Values", "targetDensity", targetDensity);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetPressureMultiplier(float pressureMultiplier)
	{
		forceDensityComputeShader.SetValue("Values", "pressureMultiplier", pressureMultiplier);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetNearPressureRatio(float nearPressureRatio)
	{
		forceDensityComputeShader.SetValue("Values", "nearPressureRatio", nearPressureRatio);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetGravity(float gravity)
	{
		forceDensityComputeShader.SetValue("Values", "gravity", gravity);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetMaxVelocity(float maxVelocity)
	{
		rungeKutta2Step1ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
		rungeKutta2Step2ComputeShader.SetValue("ShaderValues", "maxVelocity", maxVelocity);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetFluidBounds(const Bounds& bounds)
	{
		boundaryCollisionsComputeShader.SetValue("Values", "boundsMin", bounds.GetMin());
		boundaryCollisionsComputeShader.SetValue("Values", "boundsMax", bounds.GetMax());
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetAttractorRadius(float attractorRadius)
	{
		forceDensityComputeShader.SetValue("Values", "attractorRadius", attractorRadius);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetAttractorStrength(float attractorStrength)
	{
		forceDensityComputeShader.SetValue("Values", "attractorStrength", attractorStrength);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetAttractorState(int attractorState)
	{
		forceDensityComputeShader.SetValue("Values", "attractorState", attractorState);
	}
	void SphFluid2dGpuSolver::ComputeShaders::SetAttractorPoint(const Float2& attractorPoint)
	{
		forceDensityComputeShader.SetValue("Values", "attractorPoint", attractorPoint);
	}




	// Public methods:
	// Ordinary Differential Equation Solvers:
	void SphFluid2dGpuSolver::TimeStepRungeKutta2(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
        // Scratch data buffers:
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;
		BufferTyped<Float2> forceDensityBuffer = scratchData.forceDensityBuffer;
		BufferTyped<float> nearDensityBuffer = scratchData.nearDensityBuffer;
        BufferTyped<Float2> tempBuffer0 = scratchData.tempBuffer0;
        BufferTyped<Float2> tempBuffer1 = scratchData.tempBuffer1;
        BufferTyped<Float2> tempBuffer2 = scratchData.tempBuffer2;
        BufferTyped<Float2> tempBuffer3 = scratchData.tempBuffer3;
        BufferTyped<Float2> tempBuffer4 = scratchData.tempBuffer4;
        BufferTyped<Float2> tempBuffer5 = scratchData.tempBuffer5;
        BufferTyped<Float2> tempBuffer6 = scratchData.tempBuffer6;
        BufferTyped<Float2> tempBuffer7 = scratchData.tempBuffer7;
        BufferTyped<Float2> kp1Buffer = scratchData.kp1Buffer;
        BufferTyped<Float2> kv1Buffer = scratchData.kv1Buffer;
        BufferTyped<Float2> tempPositionBuffer = scratchData.tempPositionBuffer;
        BufferTyped<Float2> tempVelocityBuffer = scratchData.tempVelocityBuffer;
        // Triple buffers:
		BufferTyped<Float2> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float2> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<float> destinationDensityBuffer = tripleData.densityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationNormalBuffer = tripleData.normalBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<float> destinationCurvatureBuffer = tripleData.curvatureBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);

		// Update hash grid for fast nearest neighbor particle look up:
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		if (settings.useHashGridOptimization)
		{
			ComputeCellKeys(computeShaders, cellKeyBuffer, sourcePositionBuffer);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

			GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBuffer, sortPermutationBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

			ComputeStartIndices(computeShaders, startIndexBuffer, cellKeyBuffer);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, sourcePositionBuffer, tempBuffer0, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, sourceVelocityBuffer, tempBuffer1, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}

		// First Runge-Kutta step:
		BufferTyped<Float2> currentPositionBuffer = settings.useHashGridOptimization ? tempBuffer0 : sourcePositionBuffer;
		BufferTyped<Float2> currentVelocityBuffer = settings.useHashGridOptimization ? tempBuffer1 : sourceVelocityBuffer;
		ComputeDensities(computeShaders, destinationDensityBuffer, nearDensityBuffer, currentPositionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeNormalsAndCurvatures(computeShaders, destinationNormalBuffer, destinationCurvatureBuffer, destinationDensityBuffer, currentPositionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeForceDensities(computeShaders, forceDensityBuffer, destinationDensityBuffer, nearDensityBuffer, currentPositionBuffer, currentVelocityBuffer, destinationNormalBuffer, destinationCurvatureBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeRungeKutta2Step1(computeShaders, dt, forceDensityBuffer, destinationDensityBuffer, currentPositionBuffer, currentVelocityBuffer, kp1Buffer, kv1Buffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Update hash grid for fast nearest neighbor particle look up:
		if (settings.useHashGridOptimization)
		{
			ComputeCellKeys(computeShaders, cellKeyBuffer, tempPositionBuffer);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

			GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBuffer, sortPermutationBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

			ComputeStartIndices(computeShaders, startIndexBuffer, cellKeyBuffer);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, tempPositionBuffer, tempBuffer2, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, tempVelocityBuffer, tempBuffer3, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kp1Buffer, tempBuffer4, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kv1Buffer, tempBuffer5, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentPositionBuffer, tempBuffer6, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentVelocityBuffer, tempBuffer7, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
		BufferTyped<Float2> secondStepPositionBuffer = settings.useHashGridOptimization ? tempBuffer2 : tempPositionBuffer;
		BufferTyped<Float2> secondStepVelocityBuffer = settings.useHashGridOptimization ? tempBuffer3 : tempVelocityBuffer;
		BufferTyped<Float2> secondStepKp1Buffer = settings.useHashGridOptimization ? tempBuffer4 : kp1Buffer;
		BufferTyped<Float2> secondStepKv1Buffer = settings.useHashGridOptimization ? tempBuffer5 : kv1Buffer;
		BufferTyped<Float2> orderedSourcePositionBuffer = settings.useHashGridOptimization ? tempBuffer6 : sourcePositionBuffer;
		BufferTyped<Float2> orderedSourceVelocityBuffer = settings.useHashGridOptimization ? tempBuffer7 : sourceVelocityBuffer;

		// Second Runge-Kutta step:
		ComputeDensities(computeShaders, destinationDensityBuffer, nearDensityBuffer, secondStepPositionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeNormalsAndCurvatures(computeShaders, destinationNormalBuffer, destinationCurvatureBuffer, destinationDensityBuffer, secondStepPositionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeForceDensities(computeShaders, forceDensityBuffer, destinationDensityBuffer, nearDensityBuffer, secondStepPositionBuffer, secondStepVelocityBuffer, destinationNormalBuffer, destinationCurvatureBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeRungeKutta2Step2(computeShaders, dt, forceDensityBuffer, destinationDensityBuffer, secondStepKp1Buffer, secondStepKv1Buffer, secondStepVelocityBuffer, orderedSourcePositionBuffer, orderedSourceVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, destinationPositionBuffer, destinationVelocityBuffer);
	}



	// Data management:
	void SphFluid2dGpuSolver::ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius)
	{
		int hashGridSize = math::NextPrimeAbove(2 * tripleData.ParticleCount());
		Uint3 threadCount(tripleData.ParticleCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.resetDataComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("CallValues", "hashGridSize", hashGridSize);
		callProperties.SetValue("CallValues", "initialDistributionRadius", initialDistributionRadius);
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
	void SphFluid2dGpuSolver::ComputeCellKeys(ComputeShaders& computeShaders, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float2> positionBuffer)
	{
		Uint3 threadCount(cellKeyBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.cellKeysComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
	}
	void SphFluid2dGpuSolver::ComputeStartIndices(ComputeShaders& computeShaders, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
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
	void SphFluid2dGpuSolver::ComputeDensities(ComputeShaders& computeShaders, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(densityBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
	}
	void SphFluid2dGpuSolver::ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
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
	void SphFluid2dGpuSolver::ComputeForceDensities(ComputeShaders& computeShaders, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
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
	void SphFluid2dGpuSolver::ComputeRungeKutta2Step1(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempPositionBuffer, BufferTyped<Float2> tempVelocityBuffer)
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
	void SphFluid2dGpuSolver::ComputeRungeKutta2Step2(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempVelocityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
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
	void SphFluid2dGpuSolver::ComputeBoundaryCollisions(ComputeShaders& computeShaders, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.boundaryCollisionsComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
}