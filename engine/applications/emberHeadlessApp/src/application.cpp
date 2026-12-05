#include "application.h"
#include "commonRendererCreateInfo.h"
#include "compute.h"
#include "core.h"
#include "emberMath.h"
#include "emberTime.h"
#include "eventSystem.h"
#include "gui.h"
#include "logger.h"
#include "profiler.h"
#include "renderer.h"
#include "window.h"
#include "world.h"
// Backends:
#include "nullWindow.h"
#include "vulkanBackend.h"
#include "nullGui.h"



namespace emberApplication
{
    using namespace emberCore;


    
	// Public Methods:
	// Constructor/Destructor:
	void Application::Init(const CreateInfo& applicationCreateInfo)
	{
		try
		{
			// Window backend:
			emberBackendInterface::IWindow* pIWindow = new nullWindowBackend::Window();

			// Gpu backend:
			emberCommon::RendererCreateInfo rendererCreateInfo = {};
			rendererCreateInfo.vSyncEnabled = applicationCreateInfo.vSyncEnabled;		            // project settings.
			rendererCreateInfo.framesInFlight = applicationCreateInfo.framesInFlight;	            // project settings.
			rendererCreateInfo.msaaSampleCount = applicationCreateInfo.msaaSampleCount;	            // project settings.
			rendererCreateInfo.renderWidth = applicationCreateInfo.renderWidth;			            // project settings.
			rendererCreateInfo.renderHeight = applicationCreateInfo.renderHeight;		            // project settings.
			rendererCreateInfo.enableGui = true;										            // application dependent.
			rendererCreateInfo.enableDockSpace = true;									            // application dependent.
			rendererCreateInfo.maxDirectionalLights = applicationCreateInfo.maxDirectionalLights;   // clamped to 1-MAX_DIR_LIGHTS in renderer.
			rendererCreateInfo.maxPositionalLights = applicationCreateInfo.maxPositionalLights;     // clamped to 1-MAX_POS_LIGHTS in renderer.
			rendererCreateInfo.shadowMapResolution = applicationCreateInfo.shadowMapResolution;     // clamped to 1-SHADOW_MAP_RESOLUTION in renderer.
			emberBackendInterface::IGpuBackend* pIGpuBackend = new vulkanRendererBackend::VulkanBackend(rendererCreateInfo, pIWindow);

			// Gui backend:
			emberBackendInterface::IGui* pIGui = new nullGuiBackend::Gui();

			// Init core:
			Core::Init(pIWindow, pIGpuBackend, pIGui);
			emberEcs::World::Init();
		}
		catch (...)
		{
			emberLogger::Logger::TerminateWithCurrentException("Application::Init");
		}
	}
	void Application::Clear()
	{
		emberEcs::World::Clear();
		Core::Clear();
	}



	// Main loop:
	void Application::Run()
	{
		try
		{
			bool running = true;
			Time::Reset();

			while (running)
			{
				PROFILE_FUNCTION();
				Time::Update();

				Renderer::CollectGarbage();
				running = EventSystem::ProcessEvents();

				// EarlyUpdate:
				{
					EventConsumerScope consumerScope(EventSystem::Consumer::game);
					emberEcs::World::EarlyUpdate();
				}
				// Gui Update:
				{
					EventConsumerScope consumerScope(EventSystem::Consumer::gui);
					Gui::Update();  // contains hidden nested EventConsumerScope consumerScope(EventSystem::Consumer::editor);
				}
				// Update/FixedUpdate/LateUpdate
				{
					EventConsumerScope consumerScope(EventSystem::Consumer::game);
					emberEcs::World::Update();

					// Skip delayed physics updates:
					// Runs at most one fixed update per render frame. This avoids stacking physics work when a frame is late, but drops simulation steps under load.
					//if (Time::UpdatePhysics(true))
					//{
					//	Compute::Physics::BeginSession();
					//	emberEcs::World::FixedUpdate();
					//	Compute::Physics::EndSession();
					//}
					// Batch delayed physics updates:
					// Runs every pending fixed update. This preserves fixed-step catch-up, but can create large frames.
					if (Time::ShouldUpdatePhysics())
					{
						Compute::Physics::BeginSession();
						while (Time::UpdatePhysics())
							emberEcs::World::FixedUpdate();
						Compute::Physics::EndSession();
					}

					emberEcs::World::LateUpdate();
				}
				Renderer::RenderFrame();
				emberEcs::World::OnDestroy();
			}
			Renderer::WaitDeviceIdle();
		}
		catch (...)
		{
			emberLogger::Logger::TerminateWithCurrentException("Application::Run");
		}
	}
}