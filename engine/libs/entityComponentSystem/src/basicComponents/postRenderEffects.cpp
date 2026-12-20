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

	}
	PostRenderEffects::~PostRenderEffects()
	{
		
	}



	// Reflection callback:
	void PostRenderEffects::RegisterReflection()
	{
		if (Reflection::IsRegistered<PostRenderEffects>())
			return;

		Component::RegisterReflection();
		Reflection::Register<PostRenderEffects>()
			.Base<Component>()
			.Property<&PostRenderEffects::m_effects>("effects").Serializable();
	}



	// Overrides:
	void PostRenderEffects::OnCreate()
	{
		// An explicitly empty list of effects must stay empty when copied.
		if (!m_effects)
			m_effects.emplace().push_back(ComputeShaderManager::TryGetComputeShader("postProcessing"));
	}
	void PostRenderEffects::LateUpdate()
	{
		Uint3 threadCount = Uint3(emberCore::Renderer::GetRenderWidth(), emberCore::Renderer::GetRenderHeight(), 1);
		for (ComputeShader& computeShader : *m_effects)
			CallProperties callProperties = Compute::PostRender::DispatchPostProcessingShader(computeShader, threadCount);
	}
}