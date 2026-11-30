#pragma once
#include "computeShader.h"
#include "emberCoreExport.h"
#include "texture2DOwner.h"
#include "textureCube.h"
#include <stdint.h>



namespace emberCore
{
	class EMBER_CORE_API Ssr
	{
	public: // Enums:
		enum class SsrMode
		{
			off,
			fullResolution,
			reflectionMap,
			reflectionUVMap
		};

	private: // Members:
		SsrMode m_ssrMode = SsrMode::off;
		ComputeShader m_ssrComputeShader;
		ComputeShader m_ssrReflectionMapComputeShader;
		ComputeShader m_ssrCompositComputeShader;
		ComputeShader m_ssrReflectionUvMapComputeShader;
		ComputeShader m_ssrUvCompositComputeShader;
		uint32_t m_reflectionWidth = 0;
		uint32_t m_reflectionHeight = 0;
		Texture2DOwner m_ssrReflectionTexture;
		Texture2DOwner m_ssrReflectionUvTexture;
		TextureCube m_environmentMap;

	public: // Methods:
		// Constructor/Destructor:
		Ssr();
		~Ssr();

		// Dispatch:
		void Dispatch();

		// Setters:
		void SetEnvironmentMap(const TextureCube& environmentMap);
		void SetSsrMode(SsrMode ssrMode);

		// Getters:
		bool HasEnvironmentMap() const;
		SsrMode GetSsrMode() const;

	private: // Methods:
		// Textures:
		void UpdateReflectionTextures(uint32_t renderWidth, uint32_t renderHeight);
	};
}