#pragma once
#include "computeShader.h"
#include "emberCoreExport.h"
#include "texture2d.h"
#include <array>
#include <stdint.h>



namespace emberCore
{
	class EMBER_CORE_API Ssao
	{
	public: // Enums:
		enum class SsaoMode
		{
			off,
			kernelSampled,
			bitmaskSampled
		};

	private: // Members:
		// Settings:
		SsaoMode m_ssaoMode = SsaoMode::kernelSampled;
		float m_resolutionScale = 0.5f;
		// Sampling parameters:
		int m_sampleCount = 32;
		float m_sampleRadius = 2.0f;
		float m_sampleBias = 0.01f;
		float m_occlusionStrength = 3.0f;
		// Bitmask sampling parameters:
		int m_sliceCount = 4;
		int m_samplesPerSide = 8;
		float m_sampleThickness = 0.2f;
		// Temporal reconstruction parameters:
		float m_temporalHistoryWeight = 0.9f;
		float m_temporalMinimumDepthTolerance = 0.05f;
		float m_temporalRelativeDepthTolerance = 0.02f;
		float m_temporalMinimumNormalSimilarity = 0.9f;
		int m_temporalRngSeedModulo = 8;
		// Bilateral blur parameters:
		int m_blurRadius = 1;	// in ao texels.
		float m_blurSpatialWeightScale = 0.0f;
		float m_blurMinimumDepthTolerance = 0.05f;
		float m_blurRelativeDepthTolerance = 0.02f;
		float m_blurNormalWeightExponent = 32.0f;
		// Render/sample resolution (internal):
		uint32_t m_renderWidth = 0;
		uint32_t m_renderHeight = 0;
		uint32_t m_aoWidth = 0;
		uint32_t m_aoHeight = 0;
		// History (internal):
		bool m_historyValid = false;
		uint32_t m_historyWriteIndex = 0;
		uint32_t m_rngSeed = 0;
		// Compute shaders (internal):
		ComputeShader m_ssaoKernelSampledComputeShader;
		ComputeShader m_ssaoBitmaskSampledComputeShader;
		ComputeShader m_ssaoTemporalComputeShader;
		ComputeShader m_ssaoUpsampleBlurComputeShader;
		// Textures (internal):
		Texture2dResource m_ssaoTexture;
		std::array<Texture2dResource, 2> m_ambientOcclusionHistoryTextures;
		std::array<Texture2dResource, 2> m_normalDepthHistoryTextures;

	public: // Methods:
		// Constructor/Destructor:
		Ssao();
		~Ssao();

		// History:
		void ResetHistory();

		// Dispatch:
		void Dispatch();

		// Setters:
		// Settings:
		void SetSsaoMode(SsaoMode ssaoMode);
		void SetResolutionScale(float resolutionScale);
		// Sampling parameters:
		void SetSampleCount(int sampleCount);
		void SetSampleRadius(float sampleRadius);
		void SetSampleBias(float sampleBias);
		void SetOcclusionStrength(float occlusionStrength);
		// Bitmask sampling parameters:
		void SetSliceCount(int sliceCount);
		void SetSamplesPerSide(int samplesPerSide);
		void SetSampleThickness(float sampleThickness);
		// Temporal reconstruction parameters:
		void SetTemporalHistoryWeight(float temporalHistoryWeight);
		void SetTemporalMinimumDepthTolerance(float temporalMinimumDepthTolerance);
		void SetTemporalRelativeDepthTolerance(float temporalRelativeDepthTolerance);
		void SetTemporalMinimumNormalSimilarity(float temporalMinimumNormalSimilarity);
		void SetTemporalRngSeedModulo(int temporalSeedModulo);
		// Bilateral blur parameters:
		void SetBlurRadius(int blurRadius);
		void SetBlurSpatialWeightScale(float blurSpatialWeightScale);
		void SetBlurMinimumDepthTolerance(float blurMinimumDepthTolerance);
		void SetBlurRelativeDepthTolerance(float blurRelativeDepthTolerance);
		void SetBlurNormalWeightExponent(float blurNormalWeightExponent);

		// Getters:
		// Settings:
		SsaoMode GetSsaoMode() const;
		float GetResolutionScale() const;
		// Sampling parameters:
		int GetSampleCount() const;
		float GetSampleRadius() const;
		float GetSampleBias() const;
		float GetOcclusionStrength() const;
		// Bitmask sampling parameters:
		int GetSliceCount() const;
		int GetSamplesPerSide() const;
		float GetSampleThickness() const;
		// Temporal reconstruction parameters:
		float GetTemporalHistoryWeight() const;
		float GetTemporalMinimumDepthTolerance() const;
		float GetTemporalRelativeDepthTolerance() const;
		float GetTemporalMinimumNormalSimilarity() const;
		int GetTemporalRngSeedModulo() const;
		// Bilateral blur parameters:
		int GetBlurRadius() const;
		float GetBlurSpatialWeightScale() const;
		float GetBlurMinimumDepthTolerance() const;
		float GetBlurRelativeDepthTolerance() const;
		float GetBlurNormalWeightExponent() const;

	private: // Methods:
		// Helpers:
		void UpdateTextures();
		void UpdateSamplingKernel();
		void SetSamplingParameters();
	};
}