#pragma once
#include "emberEngine.h"
using namespace emberCore;
using namespace emberEcs;



namespace fluidDynamics
{
	class SphFluid2dGpuSolver
	{
	public: // Enums/Structs:
		enum class SolverType
		{
			leapFrog,
			velocityVerlet,
			rungeKutta2
		};
		struct ComputeShaders
		{
			ComputeType computeType;
			uint32_t sessionID;
			ComputeShader resetDataComputeShader;
			ComputeShader resetRungeKuttaComputeShader;
			ComputeShader cellKeysComputeShader;
			ComputeShader startIndicesResetComputeShader;
			ComputeShader startIndicesComputeShader;
			ComputeShader densityComputeShader;
			ComputeShader normalAndCurvatureComputeShader;
			ComputeShader forceDensityComputeShader;
			ComputeShader leapFrogStep1ComputeShader;
			ComputeShader leapFrogStep2ComputeShader;
			ComputeShader velocityVerletStep1ComputeShader;
			ComputeShader velocityVerletStep2ComputeShader;
			ComputeShader rungeKutta2Step1ComputeShader;
			ComputeShader rungeKutta2Step2ComputeShader;
			ComputeShader boundaryCollisionsComputeShader;

			ComputeShaders();
			void Init();
		};
		struct Settings
		{
			SolverType solverType = SolverType::rungeKutta2;
			bool useHashGridOptimization;
			float effectRadius;
			float mass;
			float viscosity;
			float surfaceTension;
			float collisionDampening;
			float targetDensity;
			float pressureMultiplier;
			float nearPressureRatio;
			float gravity;
			float maxVelocity;
			RotatedBounds fluidBounds;
		};
		struct ScratchData
		{
			BufferTypedResource<uint32_t> cellKeyBuffer;
			BufferTypedResource<uint32_t> startIndexBuffer;
			BufferTypedResource<uint32_t> sortPermutationBuffer;
			BufferTypedResource<Float2> forceDensityBuffer;
			BufferTypedResource<float> nearDensityBuffer;
			BufferTypedResource<Float2> tempBuffer0;
			BufferTypedResource<Float2> tempBuffer1;
			BufferTypedResource<Float2> tempBuffer2;
			BufferTypedResource<Float2> tempBuffer3;
			BufferTypedResource<Float2> tempBuffer4;
			BufferTypedResource<Float2> tempBuffer5;
			BufferTypedResource<Float2> tempBuffer6;
			BufferTypedResource<Float2> tempBuffer7;
			BufferTypedResource<Float2> kp1Buffer;
			BufferTypedResource<Float2> kv1Buffer;
			BufferTypedResource<Float2> tempPositionBuffer;
			BufferTypedResource<Float2> tempVelocityBuffer;

			int ParticleCount();
			void Reallocate(int particleCount);
		};
		struct TripleData
		{
			TripleBufferResource<Float2> positionBuffer;
			TripleBufferResource<Float2> velocityBuffer;
			TripleBufferResource<float> densityBuffer;
			TripleBufferResource<Float2> normalBuffer;
			TripleBufferResource<float> curvatureBuffer;

			int ParticleCount();
			void Reallocate(int particleCount);
		};
		struct Attractor
		{
			Float2 point;
			float radius;
			float strength;
			int state;	// -1 = repulse, 0 = off, 1 = attract.
		};

	public: // Methods:
		// Ordinary Differential Equation Solvers:
		static void TimeStep(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepLeapFrog(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepVelocityVerlet(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepRungeKutta2(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);

		// Data management:
		static void ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius, const Float2& initialDistributionPosition);

		// Field computations:
		static void ComputeCellKeys(ComputeShaders& computeShaders, const Settings& settings, uint32_t hashGridSize, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float2> positionBuffer);
		static void ComputeStartIndices(ComputeShaders& computeShaders, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeDensities(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeForceDensities(ComputeShaders& computeShaders, const Settings& settings, const Attractor& attractor, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeLeapFrogStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeLeapFrogStep2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeVelocityVerletStep1(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeVelocityVerletStep2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeRungeKutta2Step1(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempPositionBuffer, BufferTyped<Float2> tempVelocityBuffer);
		static void ComputeRungeKutta2Step2(ComputeShaders& computeShaders, const Settings& settings, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempVelocityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeBoundaryCollisions(ComputeShaders& computeShaders, const Settings& settings, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);

	private: // Methods:
		static void BuildHashGrid(const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> orderedPositionBuffer, BufferTyped<Float2> orderedVelocityBuffer);
		static void ComputeNeighborFields(const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
	};
}