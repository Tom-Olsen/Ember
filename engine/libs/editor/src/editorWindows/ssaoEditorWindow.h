#pragma once
#include "editorWindow.h"
#include "ssao.h"



namespace emberEditor
{
	class SsaoEditorWindow : public emberCore::EditorWindow
	{
	private: // Members:
		emberCore::Ssao m_ssao;
		// Settings:
		emberCore::Ssao::SsaoMode m_ssaoMode;
		float m_resolutionScale;
		// Sampling parameters:
		int m_sampleCount;
		float m_sampleRadius;
		float m_sampleBias;
		float m_occlusionStrength;
		// Bitmask sampling parameters:
		int m_sliceCount;
		int m_samplesPerSide;
		float m_sampleThickness;
		// Temporal reconstruction parameters:
		float m_temporalHistoryWeight;
		float m_temporalMinimumDepthTolerance;
		float m_temporalRelativeDepthTolerance;
		float m_temporalMinimumNormalSimilarity;
		int m_temporalRngSeedModulo;
		// Bilateral blur parameters:
		int m_blurRadius;
		float m_blurSpatialWeightScale;
		float m_blurMinimumDepthTolerance;
		float m_blurRelativeDepthTolerance;
		float m_blurNormalWeightExponent;

	public: // Methods:
		// Constructor:
		SsaoEditorWindow();

		// Overrides:
		void PreRender() override;
		void Render() override;

		// Getters:
		emberCore::Ssao& GetSsao();

	private: // Methods:
		// Data synchronization:
		void GetData();
		void SetData();
	};
}