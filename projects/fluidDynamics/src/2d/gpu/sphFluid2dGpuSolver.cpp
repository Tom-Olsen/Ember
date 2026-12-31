#include "sphFluid2dGpuSolver.h"
#include "logger.h"
#include <stdexcept>



namespace fluidDynamics
{
	// ScratchData struct:
	int SphFluid2dGpuSolver::ScratchData::ParticleCount()
	{
		return forceDensityBuffer.IsEmpty() ? 0 : forceDensityBuffer.GetCount();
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
		return positionBuffer.IsEmpty() ? 0 : positionBuffer.GetCount();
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
		resetDataComputeShader = AssetManager::GetComputeShader("resetData2d");
		resetRungeKuttaComputeShader = AssetManager::GetComputeShader("resetRungeKutta2d");
		cellKeysComputeShader = AssetManager::GetComputeShader("cellKeys2d");
		startIndicesResetComputeShader = AssetManager::GetComputeShader("startIndicesReset2d");
		startIndicesComputeShader = AssetManager::GetComputeShader("startIndices2d");
		densityComputeShader = AssetManager::GetComputeShader("density2d");
		normalAndCurvatureComputeShader = AssetManager::GetComputeShader("normalAndCurvature2d");
		forceDensityComputeShader = AssetManager::GetComputeShader("forceDensity2d");
		leapFrogStep1ComputeShader = AssetManager::GetComputeShader("leapFrogStep1_2d");
		leapFrogStep2ComputeShader = AssetManager::GetComputeShader("leapFrogStep2_2d");
		velocityVerletStep1ComputeShader = AssetManager::GetComputeShader("velocityVerletStep1_2d");
		velocityVerletStep2ComputeShader = AssetManager::GetComputeShader("velocityVerletStep2_2d");
		rungeKutta2Step1ComputeShader = AssetManager::GetComputeShader("rungeKutta2Step1_2d");
		rungeKutta2Step2ComputeShader = AssetManager::GetComputeShader("rungeKutta2Step2_2d");
		boundaryCollisionsComputeShader = AssetManager::GetComputeShader("boundaryCollisions2d");
	}




	// Public methods:
	// Ordinary Differential Equation Solvers:
	void SphFluid2dGpuSolver::TimeStep(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		switch (settings.solverType)
		{
		case SolverType::leapFrog:
			TimeStepLeapFrog(dt, settings, attractor, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		case SolverType::velocityVerlet:
			TimeStepVelocityVerlet(dt, settings, attractor, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		case SolverType::rungeKutta2:
			TimeStepRungeKutta2(dt, settings, attractor, computeShaders, scratchData, tripleData, sourceDataIndex, destinationDataIndex);
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
	void SphFluid2dGpuSolver::TimeStepLeapFrog(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Buffers:
		BufferTyped<Float2> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float2> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float2> tempPositionBuffer = scratchData.tempPositionBuffer;
		BufferTyped<Float2> tempVelocityBuffer = scratchData.tempVelocityBuffer;
		BufferTyped<Float2> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> orderedPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : tempPositionBuffer;
		BufferTyped<Float2> orderedVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : tempVelocityBuffer;

		// First Leap Frog step:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		ComputeLeapFrogStep1(computeShaders, dt, sourcePositionBuffer, sourceVelocityBuffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, settings, tempPositionBuffer, tempVelocityBuffer);

		// Build hash grid for second Leap Frog step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, orderedPositionBuffer, orderedVelocityBuffer);

		// Second Leap Frog step:
		ComputeNeighborFields(settings, attractor, computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBuffer, orderedVelocityBuffer);
		ComputeLeapFrogStep2(computeShaders, settings, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), orderedPositionBuffer, orderedVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, settings, destinationPositionBuffer, destinationVelocityBuffer);
	}
	void SphFluid2dGpuSolver::TimeStepVelocityVerlet(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Buffers:
		BufferTyped<Float2> sourcePositionBuffer = tripleData.positionBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float2> sourceVelocityBuffer = tripleData.velocityBuffer.GetBuffer(sourceDataIndex);
		BufferTyped<Float2> tempPositionBuffer = scratchData.tempPositionBuffer;
		BufferTyped<Float2> tempVelocityBuffer = scratchData.tempVelocityBuffer;
		BufferTyped<Float2> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> orderedPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : tempPositionBuffer;
		BufferTyped<Float2> orderedVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : tempVelocityBuffer;

		// Build hash grid for first Velocity Verlet step:
		BufferTyped<Float2> currentPositionBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer0 : sourcePositionBuffer;
		BufferTyped<Float2> currentVelocityBuffer = settings.useHashGridOptimization ? scratchData.tempBuffer1 : sourceVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBuffer, sourceVelocityBuffer, currentPositionBuffer, currentVelocityBuffer);

		// First Velocity Verlet step:
		ComputeNeighborFields(settings, attractor, computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBuffer, currentVelocityBuffer);
		ComputeVelocityVerletStep1(computeShaders, settings, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), currentPositionBuffer, currentVelocityBuffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, settings, tempPositionBuffer, tempVelocityBuffer);

		// Build hash grid for second Velocity Verlet step:
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, orderedPositionBuffer, orderedVelocityBuffer);

		// Second Velocity Verlet step:
		ComputeNeighborFields(settings, attractor, computeShaders, scratchData, tripleData, destinationDataIndex, orderedPositionBuffer, orderedVelocityBuffer);
		ComputeVelocityVerletStep2(computeShaders, settings, dt, scratchData.forceDensityBuffer, tripleData.densityBuffer.GetBuffer(destinationDataIndex), orderedPositionBuffer, orderedVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);

		// Resolve boundary collisions:
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		ComputeBoundaryCollisions(computeShaders, settings, destinationPositionBuffer, destinationVelocityBuffer);
	}
	void SphFluid2dGpuSolver::TimeStepRungeKutta2(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex)
	{
		// Scratch data buffers:
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;
		BufferTyped<Float2> forceDensityBuffer = scratchData.forceDensityBuffer;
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
		BufferTyped<Float2> destinationPositionBuffer = tripleData.positionBuffer.GetBuffer(destinationDataIndex);
		BufferTyped<Float2> destinationVelocityBuffer = tripleData.velocityBuffer.GetBuffer(destinationDataIndex);

		// Build hash grid for first Runge-Kutta step:
		BufferTyped<Float2> currentPositionBuffer = settings.useHashGridOptimization ? tempBuffer0 : sourcePositionBuffer;
		BufferTyped<Float2> currentVelocityBuffer = settings.useHashGridOptimization ? tempBuffer1 : sourceVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, sourcePositionBuffer, sourceVelocityBuffer, currentPositionBuffer, currentVelocityBuffer);

		// First Runge-Kutta step:
		ComputeNeighborFields(settings, attractor, computeShaders, scratchData, tripleData, destinationDataIndex, currentPositionBuffer, currentVelocityBuffer);
		ComputeRungeKutta2Step1(computeShaders, settings, dt, forceDensityBuffer, destinationDensityBuffer, currentPositionBuffer, currentVelocityBuffer, kp1Buffer, kv1Buffer, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions for the intermediate Runge-Kutta state:
		ComputeBoundaryCollisions(computeShaders, settings, tempPositionBuffer, tempVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Build hash grid for second Runge-Kutta step and align first steps data:
		BufferTyped<Float2> secondStepPositionBuffer = settings.useHashGridOptimization ? tempBuffer2 : tempPositionBuffer;
		BufferTyped<Float2> secondStepVelocityBuffer = settings.useHashGridOptimization ? tempBuffer3 : tempVelocityBuffer;
		BuildHashGrid(settings, computeShaders, scratchData, tempPositionBuffer, tempVelocityBuffer, secondStepPositionBuffer, secondStepVelocityBuffer);
		if (settings.useHashGridOptimization)
		{
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kp1Buffer, tempBuffer4, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, kv1Buffer, tempBuffer5, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentPositionBuffer, tempBuffer6, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, currentVelocityBuffer, tempBuffer7, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
		BufferTyped<Float2> secondStepKp1Buffer = settings.useHashGridOptimization ? tempBuffer4 : kp1Buffer;
		BufferTyped<Float2> secondStepKv1Buffer = settings.useHashGridOptimization ? tempBuffer5 : kv1Buffer;
		BufferTyped<Float2> orderedSourcePositionBuffer = settings.useHashGridOptimization ? tempBuffer6 : sourcePositionBuffer;
		BufferTyped<Float2> orderedSourceVelocityBuffer = settings.useHashGridOptimization ? tempBuffer7 : sourceVelocityBuffer;

		// Second Runge-Kutta step:
		ComputeNeighborFields(settings, attractor, computeShaders, scratchData, tripleData, destinationDataIndex, secondStepPositionBuffer, secondStepVelocityBuffer);
		ComputeRungeKutta2Step2(computeShaders, settings, dt, forceDensityBuffer, destinationDensityBuffer, secondStepKp1Buffer, secondStepKv1Buffer, secondStepVelocityBuffer, orderedSourcePositionBuffer, orderedSourceVelocityBuffer, destinationPositionBuffer, destinationVelocityBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);

		// Resolve boundary collisions:
		ComputeBoundaryCollisions(computeShaders, settings, destinationPositionBuffer, destinationVelocityBuffer);
	}



	// Data management:
	void SphFluid2dGpuSolver::ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius, const Float2& initialDistributionPosition)
	{
		int hashGridSize = math::NextPrimeAbove(2 * tripleData.ParticleCount());
		Uint3 threadCount(tripleData.ParticleCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.resetDataComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "hashGridSize", hashGridSize);
		callProperties.SetValue("Values", "initialDistributionRadius", initialDistributionRadius);
		callProperties.SetValue("Values", "initialDistributionPosition", initialDistributionPosition);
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
	void SphFluid2dGpuSolver::ComputeCellKeys(ComputeShaders& computeShaders, const Settings& settings, uint32_t hashGridSize, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float2> positionBuffer)
	{
		Uint3 threadCount(cellKeyBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.cellKeysComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "effectRadius", settings.effectRadius);
		callProperties.SetValue("Values", "hashGridSize", (int)hashGridSize);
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
		Compute::DispatchBarrierWaitStorageWriteBeforeReadWrite(computeShaders.computeType, computeShaders.sessionID);
		{
			Uint3 threadCount(cellKeyBuffer->GetCount(), 1, 1);	// start indices only needed for each particle.
			CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.startIndicesComputeShader, threadCount, computeShaders.sessionID);
			callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
			callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
		}
	}
	void SphFluid2dGpuSolver::ComputeDensities(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(densityBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.densityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "useHashGridOptimization", (int)settings.useHashGridOptimization);
		callProperties.SetValue("Values", "effectRadius", settings.effectRadius);
		callProperties.SetValue("Values", "hashGridSize", (int)startIndexBuffer->GetCount());
		callProperties.SetValue("Values", "mass", settings.mass);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("nearDensityBuffer", nearDensityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
	}
	void SphFluid2dGpuSolver::ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(normalBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.normalAndCurvatureComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "useHashGridOptimization", (int)settings.useHashGridOptimization);
		callProperties.SetValue("Values", "effectRadius", settings.effectRadius);
		callProperties.SetValue("Values", "hashGridSize", (int)startIndexBuffer->GetCount());
		callProperties.SetValue("Values", "mass", settings.mass);
		callProperties.SetBuffer("normalBuffer", normalBuffer);
		callProperties.SetBuffer("curvatureBuffer", curvatureBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("startIndexBuffer", startIndexBuffer);
		callProperties.SetBuffer("cellKeyBuffer", cellKeyBuffer);
	}
	void SphFluid2dGpuSolver::ComputeForceDensities(ComputeShaders& computeShaders, const Settings& settings, const Attractor& attractor, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer)
	{
		Uint3 threadCount(forceDensityBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.forceDensityComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "useHashGridOptimization", (int)settings.useHashGridOptimization);
		callProperties.SetValue("Values", "effectRadius", settings.effectRadius);
		callProperties.SetValue("Values", "hashGridSize", (int)startIndexBuffer->GetCount());
		callProperties.SetValue("Values", "mass", settings.mass);
		callProperties.SetValue("Values", "viscosity", settings.viscosity);
		callProperties.SetValue("Values", "surfaceTension", settings.surfaceTension);
		callProperties.SetValue("Values", "targetDensity", settings.targetDensity);
		callProperties.SetValue("Values", "pressureMultiplier", settings.pressureMultiplier);
		callProperties.SetValue("Values", "nearPressureRatio", settings.nearPressureRatio);
		callProperties.SetValue("Values", "gravity", settings.gravity);
		callProperties.SetValue("Values", "attractorRadius", attractor.radius);
		callProperties.SetValue("Values", "attractorStrength", attractor.strength);
		callProperties.SetValue("Values", "attractorState", attractor.state);
		callProperties.SetValue("Values", "attractorPoint", attractor.point);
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
	void SphFluid2dGpuSolver::ComputeLeapFrogStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "dt", dt);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid2dGpuSolver::ComputeLeapFrogStep2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.leapFrogStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "maxVelocity", settings.maxVelocity);
		callProperties.SetValue("Values", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid2dGpuSolver::ComputeVelocityVerletStep1(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "maxVelocity", settings.maxVelocity);
		callProperties.SetValue("Values", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid2dGpuSolver::ComputeVelocityVerletStep2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.velocityVerletStep2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "maxVelocity", settings.maxVelocity);
		callProperties.SetValue("Values", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("sourcePositionBuffer", sourcePositionBuffer);
		callProperties.SetBuffer("sourceVelocityBuffer", sourceVelocityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}
	void SphFluid2dGpuSolver::ComputeRungeKutta2Step1(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempPositionBuffer, BufferTyped<Float2> tempVelocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step1ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "maxVelocity", settings.maxVelocity);
		callProperties.SetValue("Values", "dt", dt);
		callProperties.SetBuffer("forceDensityBuffer", forceDensityBuffer);
		callProperties.SetBuffer("densityBuffer", densityBuffer);
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
		callProperties.SetBuffer("kp1Buffer", kp1Buffer);
		callProperties.SetBuffer("kv1Buffer", kv1Buffer);
		callProperties.SetBuffer("tempPositionBuffer", tempPositionBuffer);
		callProperties.SetBuffer("tempVelocityBuffer", tempVelocityBuffer);
	}
	void SphFluid2dGpuSolver::ComputeRungeKutta2Step2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempVelocityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.rungeKutta2Step2ComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "maxVelocity", settings.maxVelocity);
		callProperties.SetValue("Values", "dt", dt);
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
	void SphFluid2dGpuSolver::ComputeBoundaryCollisions(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		Uint3 threadCount(positionBuffer->GetCount(), 1, 1);
		CallProperties callProperties = Compute::DispatchComputeShader(computeShaders.computeType, computeShaders.boundaryCollisionsComputeShader, threadCount, computeShaders.sessionID);
		callProperties.SetValue("Values", "boundsMin", settings.fluidBounds.localBounds.GetMin());
		callProperties.SetValue("Values", "boundsMax", settings.fluidBounds.localBounds.GetMax());
		callProperties.SetValue("Values", "collisionDampening", settings.collisionDampening);
		callProperties.SetValue("Values", "rotation", settings.fluidBounds.GetRotation4x4());
		callProperties.SetValue("Values", "inverseRotation", settings.fluidBounds.GetRotation4x4().Inverse());
		callProperties.SetBuffer("positionBuffer", positionBuffer);
		callProperties.SetBuffer("velocityBuffer", velocityBuffer);
	}

	// Private methods:
	void SphFluid2dGpuSolver::BuildHashGrid(const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> orderedPositionBuffer, BufferTyped<Float2> orderedVelocityBuffer)
	{
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<uint32_t> sortPermutationBuffer = scratchData.sortPermutationBuffer;

		// Scratch buffers are reused across force evaluations and simulation substeps:
		Compute::DispatchBarrier(computeShaders.computeType, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, emberCommon::ComputeBarrierFlag::storageRead | emberCommon::ComputeBarrierFlag::storageWrite, computeShaders.sessionID);
		if (settings.useHashGridOptimization)
		{
			ComputeCellKeys(computeShaders, settings, startIndexBuffer->GetCount(), cellKeyBuffer, positionBuffer);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			GpuSort<uint32_t>::SortPermutation(computeShaders.computeType, cellKeyBuffer, sortPermutationBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
			ComputeStartIndices(computeShaders, startIndexBuffer, cellKeyBuffer);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, positionBuffer, orderedPositionBuffer, computeShaders.sessionID);
			GpuSort<Float2>::ApplyPermutation(computeShaders.computeType, sortPermutationBuffer, velocityBuffer, orderedVelocityBuffer, computeShaders.sessionID);
			Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		}
	}
	void SphFluid2dGpuSolver::ComputeNeighborFields(const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer)
	{
		BufferTyped<uint32_t> cellKeyBuffer = scratchData.cellKeyBuffer;
		BufferTyped<uint32_t> startIndexBuffer = scratchData.startIndexBuffer;
		BufferTyped<float> densityBuffer = tripleData.densityBuffer.GetBuffer(dataIndex);
		BufferTyped<Float2> normalBuffer = tripleData.normalBuffer.GetBuffer(dataIndex);
		BufferTyped<float> curvatureBuffer = tripleData.curvatureBuffer.GetBuffer(dataIndex);

		ComputeDensities(computeShaders, settings, densityBuffer, scratchData.nearDensityBuffer, positionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeNormalsAndCurvatures(computeShaders, settings, normalBuffer, curvatureBuffer, densityBuffer, positionBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
		ComputeForceDensities(computeShaders, settings, attractor, scratchData.forceDensityBuffer, densityBuffer, scratchData.nearDensityBuffer, positionBuffer, velocityBuffer, normalBuffer, curvatureBuffer, startIndexBuffer, cellKeyBuffer);
		Compute::DispatchBarrierWaitStorageWriteBeforeRead(computeShaders.computeType, computeShaders.sessionID);
	}
}