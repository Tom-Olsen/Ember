#include "postRenderEffects.h"
#include "callProperties.h"
#include "compute.h"
#include "computeShaderManager.h"
#include "reflection.h"
#include "renderer.h"
using namespace emberCore;



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	PostRenderEffects::PostRenderEffects()
	{
		effects.push_back(ComputeShaderManager::TryGetComputeShader("postProcessing"));
	}
	PostRenderEffects::~PostRenderEffects()
	{
		effects.clear();
	}



	// Reflection callback:
	void PostRenderEffects::RegisterReflection()
	{
		if (Reflection::IsRegistered<PostRenderEffects>())
			return;

		Component::RegisterReflection();
		Reflection::Register<PostRenderEffects>().Base<Component>();
	}



	// Overrides:
	void PostRenderEffects::LateUpdate()
	{
		Uint3 threadCount = Uint3(emberCore::Renderer::GetRenderWidth(), emberCore::Renderer::GetRenderHeight(), 1);
		for (ComputeShader& computeShader : effects)
			CallProperties callProperties = Compute::PostRender::DispatchPostProcessingShader(computeShader, threadCount);
	}
}