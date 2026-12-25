#pragma once
#include "emberEngine.h"
using namespace emberCore;
using namespace emberEcs;



namespace fluidDynamics
{
	class SphFluid2dGpuSolver
	{
	public: // Structs:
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
			ComputeShader rungeKutta2Step1ComputeShader;
			ComputeShader rungeKutta2Step2ComputeShader;
			ComputeShader boundaryCollisionsComputeShader;

			ComputeShaders();
			void Init();
			void SetUseHashGridOptimization(bool useHashGridOptimization);
			void SetEffectRadius(float effectRadius);
			void SetHashGridSize(int hashGridSize);
			void SetMass(float mass);
			void SetViscosity(float viscosity);
			void SetSurfaceTension(float surfaceTension);
			void SetCollisionDampening(float collisionDampening);
			void SetTargetDensity(float targetDensity);
			void SetPressureMultiplier(float pressureMultiplier);
			void SetNearPressureRatio(float nearPressureRatio);
			void SetGravity(float gravity);
			void SetMaxVelocity(float maxVelocity);
			void SetFluidBounds(const Bounds& bounds);
			void SetAttractorRadius(float attractorRadius);
			void SetAttractorStrength(float attractorStrength);
			void SetAttractorState(int attractorState);
			void SetAttractorPoint(const Float2& attractorPoint);
		};
		struct Settings
		{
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
			Bounds fluidBounds;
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
		//static void TimeStepLeapFrog(float dt, int timeStep, const Settings& settings, Data& data, const Attractor& attractor);
		//static void TimeStepVelocityVerlet(float dt, const Settings& settings, Data& data, const Attractor& attractor);
		static void TimeStepRungeKutta2(float dt, const Settings& settings, const Attractor& attractor, ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t sourceDataIndex, uint32_t destinationDataIndex);

		// Data management:
		static void ResetData(ComputeShaders& computeShaders, ScratchData& scratchData, TripleData& tripleData, uint32_t dataIndex, float initialDistributionRadius);

		// Field computations:
		static void ComputeCellKeys(ComputeShaders& computeShaders, BufferTyped<uint32_t> cellKeyBuffer, BufferTyped<Float2> positionBuffer);
		static void ComputeStartIndices(ComputeShaders& computeShaders, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeDensities(ComputeShaders& computeShaders, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeNormalsAndCurvatures(ComputeShaders& computeShaders, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeForceDensities(ComputeShaders& computeShaders, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<float> nearDensityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> normalBuffer, BufferTyped<float> curvatureBuffer, BufferTyped<uint32_t> startIndexBuffer, BufferTyped<uint32_t> cellKeyBuffer);
		static void ComputeRungeKutta2Step1(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempPositionBuffer, BufferTyped<Float2> tempVelocityBuffer);
		static void ComputeRungeKutta2Step2(ComputeShaders& computeShaders, float dt, BufferTyped<Float2> forceDensityBuffer, BufferTyped<float> densityBuffer, BufferTyped<Float2> kp1Buffer, BufferTyped<Float2> kv1Buffer, BufferTyped<Float2> tempVelocityBuffer, BufferTyped<Float2> sourcePositionBuffer, BufferTyped<Float2> sourceVelocityBuffer, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
		static void ComputeBoundaryCollisions(ComputeShaders& computeShaders, BufferTyped<Float2> positionBuffer, BufferTyped<Float2> velocityBuffer);
	};
}