#pragma once
#include "component.h"
#include "computeShader.h"
#include <optional>
#include <vector>



namespace emberEcs
{
	class PostRenderEffects : public Component	// TMP: Replace with a SceneComponent once available.
	{
	private: // Members:
		std::optional<std::vector<emberCore::ComputeShader>> m_effects;

	public: // Methods:
		// Constructor/Destructor:
		PostRenderEffects();
		~PostRenderEffects();

		// Reflection callback:
		void RegisterReflection() override;

		// Overrides:
		void OnCreate() override;
		void LateUpdate() override;
	};
}