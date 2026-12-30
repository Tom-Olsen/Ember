#pragma once
#include "editorWindow.h"
#include "commonGuiFlags.h"
#include "gui.h"
#include "rotatedBoundsHandleTarget.h"
#include "sphFluid2dCpu.h"
#include "transformHandle.h"



namespace emberEditor
{
	struct SphFluid2dCpuEditorWindow : public emberCore::EditorWindow
	{
		// Easy access to emberEngine Gui:
		using Gui = emberCore::Gui;

	private:
		TransformHandle m_transformHandle;
		RotatedBoundsHandleTarget m_boundsHandleTarget;
		fluidDynamics::SphFluid2dCpu* m_pScript;
		// Time:
		bool m_isRunning;
		float m_timeScale;
		float m_physicsTimeScale;
		fluidDynamics::SphFluid2dCpuSolver::SolverType m_solverType;
		// Fluid:
		bool m_useGridOptimization;
		int m_particleCount;
		RotatedBounds m_fluidBounds;
		float m_initialDistributionRadius;
		Float2 m_initialDistributionPosition;
		float m_effectRadius;
		float m_mass;
		float m_viscosity;
		float m_surfaceTension;
		float m_collisionDampening;
		float m_targetDensity;
		float m_pressureMultiplier;
		float m_nearPressureRatio;
		float m_maxVelocity;
		// Forces:
		float m_gravity;
		float m_attractorRadius;
		float m_attractorStrength;
		// Visuals:
		bool m_enableFluidHandle = true;
		// Particles:
		int m_colorMode;
		float m_visualRadius;

	public:
		SphFluid2dCpuEditorWindow(fluidDynamics::SphFluid2dCpu* pScript)
		{
			m_name = "Sph Fluid 2d Cpu";
			m_ID = 0;
			m_windowFlags = emberCommon::GuiWindowFlags::none;
			m_wantCaptureEvents = true;
			m_nameID = m_name + "##" + std::to_string(m_ID);
			m_pScript = pScript;
			m_fluidBounds = m_pScript->GetFluidBounds();
			m_boundsHandleTarget.SetBounds(&m_fluidBounds);
			m_transformHandle.SetTarget(&m_boundsHandleTarget);
			GetData();
		}
		void PreRender() override
		{
			if (m_pScript->GetIsBenchmarking() || !m_enableFluidHandle)
				return;
			m_transformHandle.ConsumeModeHotkeys();
			m_transformHandle.Update();
			m_transformHandle.Draw();
			if (m_fluidBounds != m_pScript->GetFluidBounds())
				m_pScript->SetFluidBounds(m_fluidBounds);
		}
		void Render() override
		{
			// Start Gui:
			GetData();
			Gui::BeginDisabled(m_pScript->GetIsBenchmarking());

			// Time:
			Gui::SeparatorText("Time");
			Gui::DragFloat("Time Scale:", &m_timeScale);
			Gui::DragFloat("Physics Time Scale:", &m_physicsTimeScale);
			Gui::Text(("Time Step:" + std::to_string(m_pScript->GetTimeStep())).c_str());
			Gui::SeparatorText("Solver");
			if (Gui::Selectable("LeapFrog", m_solverType == fluidDynamics::SphFluid2dCpuSolver::SolverType::leapFrog))
				m_solverType = fluidDynamics::SphFluid2dCpuSolver::SolverType::leapFrog;
			if (Gui::Selectable("VelocityVerlet", m_solverType == fluidDynamics::SphFluid2dCpuSolver::SolverType::velocityVerlet))
				m_solverType = fluidDynamics::SphFluid2dCpuSolver::SolverType::velocityVerlet;
			if (Gui::Selectable("RungeKutta2", m_solverType == fluidDynamics::SphFluid2dCpuSolver::SolverType::rungeKutta2))
				m_solverType = fluidDynamics::SphFluid2dCpuSolver::SolverType::rungeKutta2;
			// Fluid:
			Gui::SeparatorText("Fluid");
			Gui::Checkbox("Use Grid Optimization:", &m_useGridOptimization);
			Gui::DragInt("Particle Count:", &m_particleCount);
			Gui::DragFloat3("Bounds Position:", &m_fluidBounds.localBounds.center);
			Gui::DragFloat("Initial Distribution Radius:", &m_initialDistributionRadius, 0.1f, 1.0f);
			Gui::DragFloat2("Initial Distribution Position:", &m_initialDistributionPosition);
			Gui::DragFloat("Effect Radius:", &m_effectRadius, 0.1f, 1.0f);
			Gui::DragFloat("Mass:", &m_mass, 0.1f, 1.0f);
			Gui::DragFloat("Viscosity:", &m_viscosity, 0.1f, 1.0f);
			Gui::DragFloat("Surface Tension:", &m_surfaceTension, 0.1f, 1.0f);
			Gui::DragFloat("Collision Dampening:", &m_collisionDampening, 0.1f, 1.0f);
			Gui::DragFloat("Target Density:", &m_targetDensity, 0.1f, 1.0f);
			Gui::DragFloat("Pressure Multiplier:", &m_pressureMultiplier, 0.1f, 1.0f);
			Gui::DragFloat("Near Pressure Ratio:", &m_nearPressureRatio, 0.01f, 0.0f);
			Gui::DragFloat("Max Velocity:", &m_maxVelocity,0.1f, 1.0f);
			// Forces:
			Gui::SeparatorText("Forces");
			Gui::DragFloat("Gravity:", &m_gravity,0.1f, 1.0f);
			Gui::DragFloat("Attractor Radius:", &m_attractorRadius,0.1f, 1.0f);
			Gui::DragFloat("Attractor Strength:", &m_attractorStrength,0.1f, 1.0f);
			// Visuals:
			Gui::SeparatorText("Particle Visuals");
			if (Gui::Checkbox("Enable Fluid Handle:", &m_enableFluidHandle))
			{
				if (m_enableFluidHandle)
					m_transformHandle.SetTarget(&m_boundsHandleTarget);
				else
					m_transformHandle.ClearTarget();
			}
			Gui::DragInt("Color Mode:", &m_colorMode);
			Gui::DragFloat("Visual Radius:", &m_visualRadius, 0.1f, 1.0f);

			// Buttons:
			Gui::SeparatorText("Buttons");
			static bool step = false;
			if (step)
				step = m_isRunning = false;
			if (Gui::Button("Step"))
				step = m_isRunning = true;
			if (Gui::Button("Reset Simulation"))
				m_pScript->Reset();
			if (Gui::Button("Print"))
				m_pScript->Print();
			if (Gui::Button("Benchmark"))
				m_pScript->Benchmark();

			// Benchmark timer:
			if (m_pScript->GetIsBenchmarking())
			{
				Gui::SameLine();
				Gui::Text("%.1fs", m_pScript->GetBenchmarkRemainingTime());
			}

			// End Gui:
			Gui::EndDisabled();
			if (!m_pScript->GetIsBenchmarking())
				SetData();
		}

	private:
		void GetData()
		{
			// Time:
			m_isRunning = m_pScript->GetIsRunning();
			m_timeScale = m_pScript->GetTimeScale();
			m_physicsTimeScale = m_pScript->GetPhysicsTimeScale();
			m_solverType = m_pScript->GetSolverType();
			// Fluid:
			m_useGridOptimization = m_pScript->GetUseGridOptimization();
			m_particleCount = m_pScript->GetParticleCount();
			m_fluidBounds = m_pScript->GetFluidBounds();
			m_initialDistributionRadius = m_pScript->GetInitialDistributionRadius();
			m_initialDistributionPosition = m_pScript->GetInitialDistributionPosition();
			m_effectRadius = m_pScript->GetEffectRadius();
			m_mass = m_pScript->GetMass();
			m_viscosity = m_pScript->GetViscosity();
			m_surfaceTension = m_pScript->GetSurfaceTension();
			m_collisionDampening = m_pScript->GetCollisionDampening();
			m_targetDensity = m_pScript->GetTargetDensity();
			m_pressureMultiplier = m_pScript->GetPressureMultiplier();
			m_nearPressureRatio = m_pScript->GetNearPressureRatio();
			m_maxVelocity = m_pScript->GetMaxVelocity();
			// Forces:
			m_gravity = m_pScript->GetGravity();
			m_attractorRadius = m_pScript->GetAttractorRadius();
			m_attractorStrength = m_pScript->GetAttractorStrength();
			// Particles:
			m_colorMode = m_pScript->GetColorMode();
			m_visualRadius = m_pScript->GetVisualRadius();
		}
		void SetData()
		{
			// Time:
			m_pScript->SetIsRunning(m_isRunning);
			m_pScript->SetTimeScale(m_timeScale);
			m_pScript->SetPhysicsTimeScale(m_physicsTimeScale);
			m_pScript->SetSolverType(m_solverType);
			// Fluid:
			m_pScript->SetUseHashGridOptimization(m_useGridOptimization);
			m_pScript->SetParticleCount(m_particleCount);
			m_pScript->SetFluidBounds(m_fluidBounds);
			m_pScript->SetInitialDistributionRadius(m_initialDistributionRadius);
			m_pScript->SetInitialDistributionPosition(m_initialDistributionPosition);
			m_pScript->SetEffectRadius(m_effectRadius);
			m_pScript->SetMass(m_mass);
			m_pScript->SetViscosity(m_viscosity);
			m_pScript->SetSurfaceTension(m_surfaceTension);
			m_pScript->SetCollisionDampening(m_collisionDampening);
			m_pScript->SetTargetDensity(m_targetDensity);
			m_pScript->SetPressureMultiplier(m_pressureMultiplier);
			m_pScript->SetNearPressureRatio(m_nearPressureRatio);
			m_pScript->SetMaxVelocity(m_maxVelocity);
			// Forces:
			m_pScript->SetGravity(m_gravity);
			m_pScript->SetAttractorRadius(m_attractorRadius);
			m_pScript->SetAttractorStrength(m_attractorStrength);
			// Particles:
			m_pScript->SetColorMode(m_colorMode);
			m_pScript->SetVisualRadius(m_visualRadius);
		}
	};
}