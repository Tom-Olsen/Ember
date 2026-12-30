#include "sphFluid2dCpuSolver.h"
#include "hashGrid2d.h"
#include "smoothingKernals2d.h"
#include <stdexcept>



namespace fluidDynamics
{
	// Internal constants:
	std::array<Int2, 9> offsets =
	{
		Int2(-1, -1), Int2(-1, 0), Int2(-1, 1),
		Int2( 0, -1), Int2( 0, 0), Int2( 0, 1),
		Int2( 1, -1), Int2( 1, 0), Int2( 1, 1)
	};



	// Public structs:
	int SphFluid2dCpuSolver::Data::ParticleCount()
	{
		return static_cast<int>(positions.size());
	}
	void SphFluid2dCpuSolver::Data::Reallocate(int particleCount)
	{
		// Reallocate:
		positions.resize(particleCount);
		velocities.resize(particleCount);
		densities.resize(particleCount);
		nearDensities.resize(particleCount);
		normals.resize(particleCount);
		curvatures.resize(particleCount);
		forceDensities.resize(particleCount);

		// Reset all entries to zero:
		std::fill(positions.begin(), positions.end(), Float2::zero);
		std::fill(velocities.begin(), velocities.end(), Float2::zero);
		std::fill(densities.begin(), densities.end(), 0.0f);
		std::fill(nearDensities.begin(), nearDensities.end(), 0.0f);
		std::fill(normals.begin(), normals.end(), Float2::zero);
		std::fill(curvatures.begin(), curvatures.end(), 0.0f);
		std::fill(forceDensities.begin(), forceDensities.end(), Float2::zero);
	}
	void SphFluid2dCpuSolver::RungeKutta::Reallocate(int particleCount)
	{
		// Reallocate:
		kp1.resize(particleCount);
		kv1.resize(particleCount);
		tempPositions.resize(particleCount);
		tempVelocities.resize(particleCount);

		// Reset all entries to zero:
		std::fill(kp1.begin(), kp1.end(), Float2::zero);
		std::fill(kv1.begin(), kv1.end(), Float2::zero);
		std::fill(tempPositions.begin(), tempPositions.end(), Float2::zero);
		std::fill(tempVelocities.begin(), tempVelocities.end(), Float2::zero);
	}



	// Public methods:
	// Ordinary Differential Equation Solvers:
	void SphFluid2dCpuSolver::TimeStep(float dt, const Settings& settings, const Attractor& attractor, Data& data, RungeKutta& rungeKutta)
	{
		switch (settings.solverType)
		{
		case SolverType::leapFrog:
			TimeStepLeapFrog(dt, settings, attractor, data);
			break;
		case SolverType::velocityVerlet:
			TimeStepVelocityVerlet(dt, settings, attractor, data);
			break;
		case SolverType::rungeKutta2:
			TimeStepRungeKutta2(dt, settings, attractor, data, rungeKutta);
			break;
		default:
			throw std::invalid_argument("Invalid SPH solver type.");
		}
	}
	void SphFluid2dCpuSolver::TimeStepLeapFrog(float dt, const Settings& settings, const Attractor& attractor, Data& data)
	{
		// First Leap Frog step:
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			data.positions[i] += 0.5f * dt * data.velocities[i];
			BoundaryCollisions(data.positions[i], data.velocities[i], settings);
		}

		// Second Leap Frog step:
		BuildHashGrid(settings, data.positions, data.velocities);
		ComputeNeighborFields(settings, attractor, data, data.positions, data.velocities);
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			Float2 acceleration = data.forceDensities[i] / math::Max(data.densities[i], 1e-8f);
			data.velocities[i] += dt * acceleration;
			ClampVelocity(data.velocities[i], settings.maxVelocity);
			data.positions[i] += 0.5f * dt * data.velocities[i];
			BoundaryCollisions(data.positions[i], data.velocities[i], settings);
		}
	}
	void SphFluid2dCpuSolver::TimeStepVelocityVerlet(float dt, const Settings& settings, const Attractor& attractor, Data& data)
	{
		// First Velocity Verlet step:
		BuildHashGrid(settings, data.positions, data.velocities);
		ComputeNeighborFields(settings, attractor, data, data.positions, data.velocities);
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			Float2 acceleration = data.forceDensities[i] / math::Max(data.densities[i], 1e-8f);
			data.velocities[i] += 0.5f * dt * acceleration;
			ClampVelocity(data.velocities[i], settings.maxVelocity);
			data.positions[i] += dt * data.velocities[i];
			BoundaryCollisions(data.positions[i], data.velocities[i], settings);
		}

		// Second Velocity Verlet step:
		BuildHashGrid(settings, data.positions, data.velocities);
		ComputeNeighborFields(settings, attractor, data, data.positions, data.velocities);
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			Float2 acceleration = data.forceDensities[i] / math::Max(data.densities[i], 1e-8f);
			data.velocities[i] += 0.5f * dt * acceleration;
			ClampVelocity(data.velocities[i], settings.maxVelocity);
			BoundaryCollisions(data.positions[i], data.velocities[i], settings);
		}
	}
	void SphFluid2dCpuSolver::TimeStepRungeKutta2(float dt, const Settings& settings, const Attractor& attractor, Data& data, RungeKutta& rungeKutta)
	{
		// Runge Kutta coefficients:
		constexpr float a1 = 1.0f / 3.0f;
		constexpr float a2 = 2.0f / 3.0f;
		constexpr float q = 3.0f / 4.0f;

		// First Runge-Kutta step:
		BuildHashGrid(settings, data.positions, data.velocities);
		ComputeNeighborFields(settings, attractor, data, data.positions, data.velocities);
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			Float2 acceleration = data.forceDensities[i] / math::Max(data.densities[i], 1e-8f);
			rungeKutta.kp1[i] = data.velocities[i];
			rungeKutta.kv1[i] = acceleration;
			rungeKutta.tempPositions[i] = data.positions[i] + q * rungeKutta.kp1[i] * dt;
			rungeKutta.tempVelocities[i] = data.velocities[i] + q * rungeKutta.kv1[i] * dt;
			ClampVelocity(rungeKutta.tempVelocities[i], settings.maxVelocity);

			// Resolve boundary collisions for the intermediate Runge-Kutta state:
			BoundaryCollisions(rungeKutta.tempPositions[i], rungeKutta.tempVelocities[i], settings);
		}

		// Build hash grid for second Runge-Kutta step and align first steps data:
		if (settings.pHashGrid != nullptr)
		{
			BuildHashGrid(settings, rungeKutta.tempPositions, rungeKutta.tempVelocities);
			settings.pHashGrid->ApplySort(rungeKutta.kp1);
			settings.pHashGrid->ApplySort(rungeKutta.kv1);
			settings.pHashGrid->ApplySort(data.positions);
			settings.pHashGrid->ApplySort(data.velocities);
		}

		// Second Runge-Kutta step:
		ComputeNeighborFields(settings, attractor, data, rungeKutta.tempPositions, rungeKutta.tempVelocities);
		for (int i = 0; i < data.ParticleCount(); i++)
		{
			Float2 acceleration = data.forceDensities[i] / math::Max(data.densities[i], 1e-8f);
			Float2 kp2 = rungeKutta.tempVelocities[i];
			Float2 kv2 = acceleration;
			data.positions[i] += (a1 * rungeKutta.kp1[i] + a2 * kp2) * dt;
			data.velocities[i] += (a1 * rungeKutta.kv1[i] + a2 * kv2) * dt;
			ClampVelocity(data.velocities[i], settings.maxVelocity);
			BoundaryCollisions(data.positions[i], data.velocities[i], settings);
		}
	}



	// Data management:
	void SphFluid2dCpuSolver::ResetData(Data& data, float initialDistributionRadius, const Float2& initialDistributionPosition)
	{
		// Place the particles on a square lattice, one shell after the other:
		int outerShellRadius = 0;
		while ((2 * outerShellRadius + 1) * (2 * outerShellRadius + 1) < data.ParticleCount())
			outerShellRadius++;
		float spacing = (outerShellRadius > 0) ? initialDistributionRadius / outerShellRadius : 0.0f;

		int index = 0;
		for (int shellRadius = 0; index < data.ParticleCount(); shellRadius++)
		{
			for (int y = -shellRadius; y <= shellRadius; y++)
			{
				for (int x = -shellRadius; x <= shellRadius && index < data.ParticleCount(); x++)
				{
					if (math::Max(math::Abs(x), math::Abs(y)) != shellRadius)
						continue;
					data.positions[index] = initialDistributionPosition + spacing * Float2(x, y);
					index++;
				}
			}
		}
	}



	// Particle computations:
	float SphFluid2dCpuSolver::Density(int particleIndex, const Settings& settings, const std::vector<Float2>& positions)
	{
		float density = 0;
		for (int i = 0; i < positions.size(); i++)
		{
			Float2 offset = positions[particleIndex] - positions[i];
			float r = offset.Length();
			if (r < settings.effectRadius)
				density += settings.mass * smoothingKernals::Poly6(r, settings.effectRadius);
		}
		return density;
	}
	float SphFluid2dCpuSolver::Density(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, HashGrid2d& hashGrid)
	{
		float density = 0;
		Int2 particleCell = hashGrid.Cell(positions[particleIndex], settings.effectRadius);
		for (const Int2& offset : offsets)
		{
			Int2 neighbourCell = particleCell + offset;
			const uint32_t cellKey = hashGrid.GetCellKey(neighbourCell);
			uint32_t otherIndex = hashGrid.GetStartIndex(neighbourCell);

			// Skip empty cells:
			if (otherIndex == uint32_t(-1) || otherIndex >= positions.size())
				continue;

			while (otherIndex < positions.size() && hashGrid.GetCellKey(otherIndex) == cellKey)
			{
				Float2 offset = positions[particleIndex] - positions[otherIndex];
				float r = offset.Length();
				if (r < settings.effectRadius)
					density += settings.mass * smoothingKernals::Poly6(r, settings.effectRadius);
				otherIndex++;
			}
		}
		return density;
	}
	float SphFluid2dCpuSolver::NearDensity(int particleIndex, const Settings& settings, const std::vector<Float2>& positions)
	{
		float nearDensity = 0;
		for (int i = 0; i < positions.size(); i++)
		{
			Float2 offset = positions[particleIndex] - positions[i];
			float r = offset.Length();
			if (r < settings.effectRadius)
				nearDensity += settings.mass * smoothingKernals::Spiky3(r, settings.effectRadius);
		}
		return nearDensity;
	}
	float SphFluid2dCpuSolver::NearDensity(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, HashGrid2d& hashGrid)
	{
		float nearDensity = 0;
		Int2 particleCell = hashGrid.Cell(positions[particleIndex], settings.effectRadius);
		for (const Int2& offset : offsets)
		{
			Int2 neighbourCell = particleCell + offset;
			const uint32_t cellKey = hashGrid.GetCellKey(neighbourCell);
			uint32_t otherIndex = hashGrid.GetStartIndex(neighbourCell);

			if (otherIndex == uint32_t(-1) || otherIndex >= positions.size())
				continue;

			while (otherIndex < positions.size() && hashGrid.GetCellKey(otherIndex) == cellKey)
			{
				Float2 offset = positions[particleIndex] - positions[otherIndex];
				float r = offset.Length();
				if (r < settings.effectRadius)
					nearDensity += settings.mass * smoothingKernals::Spiky3(r, settings.effectRadius);
				otherIndex++;
			}
		}
		return nearDensity;
	}
	Float2 SphFluid2dCpuSolver::Normal(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities)
	{
		Float2 normal = Float2::zero;
		for (int i = 0; i < positions.size(); i++)
		{
			if (i == particleIndex)
				continue;

			Float2 offset = positions[particleIndex] - positions[i];
			float r = offset.Length();
			if (r < settings.effectRadius && r > 1e-8f)
			{
				Float2 dir = offset / r;
				normal += settings.mass / densities[i] * smoothingKernals::DPoly6(r, dir, settings.effectRadius);
			}
		}
		return normal;
	}
	Float2 SphFluid2dCpuSolver::Normal(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities, HashGrid2d& hashGrid)
	{
		Float2 normal = Float2::zero;
		Int2 particleCell = hashGrid.Cell(positions[particleIndex], settings.effectRadius);
		for (const Int2& offset : offsets)
		{
			Int2 neighbourCell = particleCell + offset;
			const uint32_t cellKey = hashGrid.GetCellKey(neighbourCell);
			uint32_t otherIndex = hashGrid.GetStartIndex(neighbourCell);

			// Skip empty cells:
			if (otherIndex == uint32_t(-1) || otherIndex >= positions.size())
				continue;

			while (otherIndex < positions.size() && hashGrid.GetCellKey(otherIndex) == cellKey)
			{
				if (otherIndex == particleIndex)
				{
					otherIndex++;
					continue;
				}

				Float2 offset = positions[particleIndex] - positions[otherIndex];
				float r = offset.Length();
				if (r < settings.effectRadius && r > 1e-8f)
				{
					Float2 dir = offset / r;
					normal += settings.mass / densities[otherIndex] * smoothingKernals::DPoly6(r, dir, settings.effectRadius);
				}
				otherIndex++;
			}
		}
		return normal;
	}
	float SphFluid2dCpuSolver::Curvature(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<Float2>& normals)
	{
		float curvature = 0.0f;
		float normalLength = normals[particleIndex].Length();
        if (normalLength > 1e-3f)
        {
		    for (int i = 0; i < positions.size(); i++)
		    {
		    	if (i == particleIndex)
		    		continue;

		    	Float2 offset = positions[particleIndex] - positions[i];
		    	float r = offset.Length();
		    	if (r < settings.effectRadius && r > 1e-8f)
		    		curvature -= settings.mass / densities[i] * smoothingKernals::DDPoly6(r, settings.effectRadius);
		    }
		    return curvature / normalLength;
        }
        else
            return 0.0f;
	}
	float SphFluid2dCpuSolver::Curvature(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<Float2>& normals, HashGrid2d& hashGrid)
	{
		float curvature = 0.0f;
		Int2 particleCell = hashGrid.Cell(positions[particleIndex], settings.effectRadius);
		float normalLength = normals[particleIndex].Length();
        if (normalLength > 1e-3f)
        {
		    for (const Int2& offset : offsets)
		    {
		    	Int2 neighbourCell = particleCell + offset;
		    	const uint32_t cellKey = hashGrid.GetCellKey(neighbourCell);
		    	uint32_t otherIndex = hashGrid.GetStartIndex(neighbourCell);

		    	// Skip empty cells:
		    	if (otherIndex == uint32_t(-1) || otherIndex >= positions.size())
		    		continue;

		    	while (otherIndex < positions.size() && hashGrid.GetCellKey(otherIndex) == cellKey)
		    	{
		    		if (otherIndex == particleIndex)
		    		{
		    			otherIndex++;
		    			continue;
		    		}

		    		Float2 offset = positions[particleIndex] - positions[otherIndex];
		    		float r = offset.Length();
		    		if (r < settings.effectRadius && r > 1e-8f)
		    			curvature -= settings.mass / densities[otherIndex] * smoothingKernals::DDPoly6(r, settings.effectRadius);
		    		otherIndex++;
		    	}
		    }
		    return curvature / normalLength;
        }
        else
		    return 0.0f;
	}
	float Pressure(float density, float targetDensity, float pressureMultiplier)
	{
		float densityError = density - targetDensity;
		return densityError * pressureMultiplier;
		//return pressureMultiplier * (math::Pow(density / targetDensity, 7.0f) - 1.0f);
	}
	float NearPressure(float nearDensity, float pressureMultiplier, float nearPressureRatio)
	{
		return nearDensity * pressureMultiplier * nearPressureRatio;
	}
	Float2 SphFluid2dCpuSolver::InternalForceDensity(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<float>& nearDensities, const std::vector<Float2>& velocities)
	{
		Float2 forceDensity = Float2::zero;
		float particlePressure = Pressure(densities[particleIndex], settings.targetDensity, settings.pressureMultiplier);
		float particleNearPressure = NearPressure(nearDensities[particleIndex], settings.pressureMultiplier, settings.nearPressureRatio);
		for (int i = 0; i < positions.size(); i++)
		{
			if (i == particleIndex)
				continue;

			Float2 offset = positions[particleIndex] - positions[i];
			float r = offset.Length();
			if (r < settings.effectRadius)
			{
				// Pressure force density:
				Float2 dir = (r < 1e-8f) ? math::Random::UniformDirection2() : offset / r;
				float otherParticlePressure = Pressure(densities[i], settings.targetDensity, settings.pressureMultiplier);
				float sharedPressure = 0.5f * (particlePressure + otherParticlePressure);
				float otherParticleNearPressure = NearPressure(nearDensities[i], settings.pressureMultiplier, settings.nearPressureRatio);
				float sharedNearPressure = 0.5f * (particleNearPressure + otherParticleNearPressure);
				forceDensity += -settings.mass * sharedPressure * smoothingKernals::DSpiky2(r, dir, settings.effectRadius) / densities[i];
				forceDensity += -settings.mass * sharedNearPressure * smoothingKernals::DSpiky3(r, dir, settings.effectRadius) / densities[i];

				// Viscosity force density:
				Float2 velocityDiff = velocities[i] - velocities[particleIndex];
				if (r > 1e-6f * settings.effectRadius)
					forceDensity += settings.viscosity * settings.mass * velocityDiff * (smoothingKernals::DDViscos(r, settings.effectRadius) / densities[i]);
			}
		}
		return forceDensity;
	}
	Float2 SphFluid2dCpuSolver::InternalForceDensity(int particleIndex, const Settings& settings, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<float>& nearDensities, const std::vector<Float2>& velocities, HashGrid2d& hashGrid)
	{
		Float2 forceDensity = Float2::zero;
		float particlePressure = Pressure(densities[particleIndex], settings.targetDensity, settings.pressureMultiplier);
		float particleNearPressure = NearPressure(nearDensities[particleIndex], settings.pressureMultiplier, settings.nearPressureRatio);

		// Internal interactions (particle-particle):
		Int2 particleCell = hashGrid.Cell(positions[particleIndex], settings.effectRadius);
		for (const Int2& offset : offsets)
		{
			Int2 neighbourCell = particleCell + offset;
			const uint32_t cellKey = hashGrid.GetCellKey(neighbourCell);
			uint32_t otherIndex = hashGrid.GetStartIndex(neighbourCell);

			// Skip empty cells:
			if (otherIndex == uint32_t(-1) || otherIndex >= positions.size())
				continue;

			while (otherIndex < positions.size() && hashGrid.GetCellKey(otherIndex) == cellKey)
			{
				if (otherIndex == particleIndex)
				{
					otherIndex++;
					continue;
				}

				Float2 otherPos = positions[otherIndex];
				Float2 otherVel = velocities[otherIndex];
				Float2 offset = positions[particleIndex] - otherPos;
				float r = offset.Length();
				if (r < settings.effectRadius)
				{
					// Pressure force density:
					Float2 dir = (r < 1e-8f) ? math::Random::UniformDirection2() : offset / r;
					float otherParticlePressure = Pressure(densities[otherIndex], settings.targetDensity, settings.pressureMultiplier);
					float sharedPressure = 0.5f * (particlePressure + otherParticlePressure);
					float otherParticleNearPressure = NearPressure(nearDensities[otherIndex], settings.pressureMultiplier, settings.nearPressureRatio);
					float sharedNearPressure = 0.5f * (particleNearPressure + otherParticleNearPressure);
					forceDensity += -settings.mass * sharedPressure * smoothingKernals::DSpiky2(r, dir, settings.effectRadius) / densities[otherIndex];
					forceDensity += -settings.mass * sharedNearPressure * smoothingKernals::DSpiky3(r, dir, settings.effectRadius) / densities[otherIndex];

					// Viscosity force density:
					Float2 velocityDiff = otherVel - velocities[particleIndex];
					if (r > 1e-6f * settings.effectRadius)
						forceDensity += settings.viscosity * settings.mass * velocityDiff * (smoothingKernals::DDViscos(r, settings.effectRadius) / densities[otherIndex]);
				}
				otherIndex++;
			}
		}
		return forceDensity;
	}
	Float2 SphFluid2dCpuSolver::ExternalForceDensity(int particleIndex, const Settings& settings, const Attractor& attractor, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<Float2>& normals, const std::vector<float>& curvatures)
	{
		// Gravity force density:
		Float2 forceDensity = densities[particleIndex] * Float2(0.0f, -settings.gravity);

        // Surface tension:
        forceDensity += settings.surfaceTension * curvatures[particleIndex] * normals[particleIndex];

		// External force density:
		Float2 offset = attractor.point - positions[particleIndex];
		float r = offset.Length();
		if (r < attractor.radius && r > 1e-8f)
		{
			r /= attractor.radius;
			forceDensity += attractor.state * attractor.strength * densities[particleIndex] * offset * r * r;
		}

		return forceDensity;
	}
	void SphFluid2dCpuSolver::BoundaryCollisions(Float2& position, Float2& velocity, const Settings& settings)
	{
		const float boundaryOffset = 1e-4f;
		Float3 boundsMin = settings.fluidBounds.localBounds.GetMin();
		Float3 boundsMax = settings.fluidBounds.localBounds.GetMax();
		Float3 center = settings.fluidBounds.localBounds.center;
		Float3x3 rotation = settings.fluidBounds.GetRotation3x3();
		Float3x3 inverseRotation = rotation.Inverse();

		// Transform simulation to bounds-local space:
		Float3 positionFluid = center + inverseRotation * (Float3(position, 0.0f) - center);
		Float3 velocityFluid = inverseRotation * Float3(velocity, 0.0f);

		// Resolve collisions in local frame (abs ensures inward movement):
		bool collided = false;
		if (positionFluid.x < boundsMin.x)
		{
			positionFluid.x = boundsMin.x + boundaryOffset;
			velocityFluid.x = math::Abs(velocityFluid.x) * settings.collisionDampening;
			collided = true;
		}
		if (positionFluid.x > boundsMax.x)
		{
			positionFluid.x = boundsMax.x - boundaryOffset;
			velocityFluid.x = -math::Abs(velocityFluid.x) * settings.collisionDampening;
			collided = true;
		}
		if (positionFluid.y < boundsMin.y)
		{
			positionFluid.y = boundsMin.y + boundaryOffset;
			velocityFluid.y = math::Abs(velocityFluid.y) * settings.collisionDampening;
			collided = true;
		}
		if (positionFluid.y > boundsMax.y)
		{
			positionFluid.y = boundsMax.y - boundaryOffset;
			velocityFluid.y = -math::Abs(velocityFluid.y) * settings.collisionDampening;
			collided = true;
		}

		// Transform bounds-local to simulation space and write back:
		if (collided)
		{
			position = Float2(center + rotation * (positionFluid - center));
			velocity = Float2(rotation * velocityFluid);
		}
	}



	// Field computations:
	void SphFluid2dCpuSolver::ComputeDensities(const Settings& settings, std::vector<float>& densities, std::vector<float>& nearDensities, const std::vector<Float2>& positions)
	{
		if (settings.pHashGrid != nullptr)
		{
			for (int i = 0; i < positions.size(); i++)
			{
				densities[i] = Density(i, settings, positions, *settings.pHashGrid);
				nearDensities[i] = NearDensity(i, settings, positions, *settings.pHashGrid);
			}
		}
		else
		{
			for (int i = 0; i < positions.size(); i++)
			{
				densities[i] = Density(i, settings, positions);
				nearDensities[i] = NearDensity(i, settings, positions);
			}
		}
	}
	void SphFluid2dCpuSolver::ComputeNormals(const Settings& settings, std::vector<Float2>& normals, const std::vector<Float2>& positions, const std::vector<float>& densities)
	{
		if (settings.pHashGrid != nullptr)
		{
			for (int i = 0; i < positions.size(); i++)
				normals[i] = Normal(i, settings, positions, densities, *settings.pHashGrid);
		}
		else
		{
			for (int i = 0; i < positions.size(); i++)
				normals[i] = Normal(i, settings, positions, densities);
		}
	}
	void SphFluid2dCpuSolver::ComputeCurvatures(const Settings& settings, std::vector<float>& curvatures, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<Float2>& normals)
	{
		if (settings.pHashGrid != nullptr)
		{
			for (int i = 0; i < positions.size(); i++)
				curvatures[i] = Curvature(i, settings, positions, densities, normals, *settings.pHashGrid);
		}
		else
		{
			for (int i = 0; i < positions.size(); i++)
				curvatures[i] = Curvature(i, settings, positions, densities, normals);
		}
	}
	void SphFluid2dCpuSolver::ComputeForceDensities(const Settings& settings, const Attractor& attractor, std::vector<Float2>& forceDensities, const std::vector<Float2>& positions, const std::vector<float>& densities, const std::vector<float>& nearDensities, const std::vector<Float2>& velocities, const std::vector<Float2>& normals, const std::vector<float>& curvatures)
	{
		if (settings.pHashGrid != nullptr)
		{
			for (int i = 0; i < positions.size(); i++)
			{
				forceDensities[i] = InternalForceDensity(i, settings, positions, densities, nearDensities, velocities, *settings.pHashGrid);
				forceDensities[i] += ExternalForceDensity(i, settings, attractor, positions, densities, normals, curvatures);
			}
		}
		else
		{
			for (int i = 0; i < positions.size(); i++)
			{
				forceDensities[i] = InternalForceDensity(i, settings, positions, densities, nearDensities, velocities);
				forceDensities[i] += ExternalForceDensity(i, settings, attractor, positions, densities, normals, curvatures);
			}
		}
	}



	// Private methods:
	void SphFluid2dCpuSolver::BuildHashGrid(const Settings& settings, std::vector<Float2>& positions, std::vector<Float2>& velocities)
	{
		if (settings.pHashGrid == nullptr)
			return;
		settings.pHashGrid->UpdateGrid(positions, settings.effectRadius);
		settings.pHashGrid->ApplySort(positions);
		settings.pHashGrid->ApplySort(velocities);
	}
	void SphFluid2dCpuSolver::ComputeNeighborFields(const Settings& settings, const Attractor& attractor, Data& data, const std::vector<Float2>& positions, const std::vector<Float2>& velocities)
	{
		ComputeDensities(settings, data.densities, data.nearDensities, positions);
		ComputeNormals(settings, data.normals, positions, data.densities);
		ComputeCurvatures(settings, data.curvatures, positions, data.densities, data.normals);
		ComputeForceDensities(settings, attractor, data.forceDensities, positions, data.densities, data.nearDensities, velocities, data.normals, data.curvatures);
	}
	void SphFluid2dCpuSolver::ClampVelocity(Float2& velocity, float maxVelocity)
	{
		float speed = velocity.Length();
		if (speed > maxVelocity)
			velocity *= maxVelocity / speed;
	}
}