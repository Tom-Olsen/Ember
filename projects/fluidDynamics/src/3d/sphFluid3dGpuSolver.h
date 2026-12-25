#pragma once
#include "emberEngine.h"
#include <array>
using namespace emberCore;
using namespace emberEcs;



namespace fluidDynamics
{
	class SphFluid3dGpuSolver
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
			ComputeShader densityTexture3dComputeShader;
			ComputeShader opticalDepthTexture3dComputeShader;

			ComputeShaders();
			void Init();
			void SetUseHashGridOptimization(bool useHashGridOptimization);
			void SetEffectRadius(float effectRadius);
			void SetHashGridSize(int hashGridSize);
			void SetMass(float mass);
			void SetViscosity(float viscosity);
			void SetSurfaceTension(float surfaceTension);
			void SetTargetDensity(float targetDensity);
			void SetPressureMultiplier(float pressureMultiplier);
			void SetNearPressureRatio(float nearPressureRatio);
			void SetGravity(float gravity);
			void SetMaxVelocity(float maxVelocity);
			void SetAttractorRadius(float attractorRadius);
			void SetAttractorStrength(float attractorStrength);
			void SetAttractorState(int attractorState);
			void SetAttractorPoint(const Float3& attractorPoint);
		};
		struct Settings
		{
			SolverType solverType = SolverType::rungeKutta2;
			bool useHashGridOptimization;
			bool computeDensityTexture3d;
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
			BufferTypedResource<Float3> forceDensityBuffer;
			BufferTypedResource<float> nearDensityBuffer;
			BufferTypedResource<Float3> tempBuffer0;
			BufferTypedResource<Float3> tempBuffer1;
			BufferTypedResource<Float3> tempBuffer2;
			BufferTypedResource<Float3> tempBuffer3;
			BufferTypedResource<Float3> tempBuffer4;
			BufferTypedResource<Float3> tempBuffer5;
			BufferTypedResource<Float3> tempBuffer6;
			BufferTypedResource<Float3> tempBuffer7;
			BufferTypedResource<Float3> kp1Buffer;
			BufferTypedResource<Float3> kv1Buffer;
			BufferTypedResource<Float3> tempPositionBuffer;
			BufferTypedResource<Float3> tempVelocityBuffer;

			int ParticleCount();
			void Reallocate(int particleCount);
		};
		struct TripleData
		{
			TripleBufferResource<Float3> positionBuffer;
			TripleBufferResource<Float3> velocityBuffer;
			TripleBufferResource<float> densityBuffer;
			TripleBufferResource<Float3> normalBuffer;
			TripleBufferResource<float> curvatureBuffer;
			std::array<Texture3dResource, PhysicsTripleBufferState::bufferCount> densityTexture3d;
			std::array<Texture3dResource, PhysicsTripleBufferState::bufferCount> opticalDepthTexture3d;
			std::array<RotatedBounds, PhysicsTripleBufferState::bufferCount> fluidBounds;
			std::array<RotatedBounds, PhysicsTripleBufferState::bufferCount> opticalDepthBounds;
			std::array<bool, PhysicsTripleBufferState::bufferCount> hasOpticalDepthTexture3d;
			std::array<Float3, PhysicsTripleBufferState::bufferCount> extinctionCoefficients;
			Uint3 densityTexture3dResolution;
			Uint3 opticalDepthTexture3dResolution;

			int ParticleCount();
			void Reallocate(int particleCount, Uint3 densityResolution, Uint3 opticalDepthResolution);
			void ReallocateDensityTexture3d(Uint3 resolution);
			void ReallocateOpticalDepthTexture3d(Uint3 resolution);
		};
		struct Attractor
		{
			Float3 point;
			float radius;
			float strength;
			int state;	// -1 = repulse, 0 = off, 1 = attract.
		};

	public: // Methods:
		// Ordinary Differential Equation Solvers:
		static void TimeStep(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepLeapFrog(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepVelocityVerlet(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);
		static void TimeStepRungeKutta2(float dt, const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);

		// Data management:
		static void ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius, const Float3& initialDistributionPosition);

		// Field computations:
		static void ComputeCellKeys(ComputeShaders& computeShaders, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float3> positionBuffer);
		static void ComputeStartIndices(ComputeShaders& computeShaders, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeDensities(ComputeShaders& computeShaders, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, BufferTyped<Float3> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeForceDensities(ComputeShaders& computeShaders, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeLeapFrogStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
		static void ComputeLeapFrogStep2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
		static void ComputeVelocityVerletStep1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
		static void ComputeVelocityVerletStep2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
		static void ComputeRungeKutta2Step1(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> kp1Buffer, BufferTyped<Float3> kv1Buffer, BufferTyped<Float3> tempPositionBuffer, BufferTyped<Float3> tempVelocityBuffer);
		static void ComputeRungeKutta2Step2(ComputeShaders& computeShaders, float dt, BufferTyped<Float3> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float3> kp1Buffer, BufferTyped<Float3> kv1Buffer, BufferTyped<Float3> tempVelocityBuffer, BufferTyped<Float3> sourcePositionBuffer, BufferTyped<Float3> sourceVelocityBuffer, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
		static void ComputeBoundaryCollisions(ComputeShaders& computeShaders, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, const RotatedBounds& fluidBounds, float collisionDampening);
		static void ComputeDensityTexture3d(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex);
		static void ComputeOpticalDepthTexture3d(ComputeShaders& computeShaders, TripleData& tripleData, uint32_t dataIndex);

	private: // Methods:
		static void BuildHashGrid(const Settings& settings, ComputeShaders& computeShaders, ScratchData& scratchData, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer, BufferTyped<Float3> orderedPositionBuffer, BufferTyped<Float3> orderedVelocityBuffer);
		static void ComputeNeighborFields(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, BufferTyped<Float3> positionBuffer, BufferTyped<Float3> velocityBuffer);
	};
}