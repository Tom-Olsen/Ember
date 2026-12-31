#include "ssaoEditorWindow.h"
#include "gui.h"
#include <string>



namespace emberEditor
{
	// Public Methods:
	// Constructor:
	SsaoEditorWindow::SsaoEditorWindow()
	{
		m_name = "Screen Space Ambient Occlusion";
		m_ID = 0;
		m_windowFlags = emberCommon::GuiWindowFlags::none;
		m_wantCaptureEvents = true;
		m_nameID = m_name + "##" + std::to_string(m_ID);
	}



	// Overrides:
	void SsaoEditorWindow::PreRender()
	{
		m_ssao.Dispatch();
	}
	void SsaoEditorWindow::Render()
	{
		GetData();

		// Settings:
		if (emberCore::Gui::Selectable("Off", m_ssaoMode == emberCore::Ssao::SsaoMode::off))
			m_ssaoMode = emberCore::Ssao::SsaoMode::off;
		if (emberCore::Gui::Selectable("Kernel sampled", m_ssaoMode == emberCore::Ssao::SsaoMode::kernelSampled))
			m_ssaoMode = emberCore::Ssao::SsaoMode::kernelSampled;
		if (emberCore::Gui::Selectable("Bitmask sampled", m_ssaoMode == emberCore::Ssao::SsaoMode::bitmaskSampled))
			m_ssaoMode = emberCore::Ssao::SsaoMode::bitmaskSampled;
		emberCore::Gui::DragFloat("Resolution scale", &m_resolutionScale, 0.01f, 0.1f, "%.4f");

		// Sampling parameters:
		emberCore::Gui::SeparatorText("Sampling parameters");
		if (m_ssaoMode == emberCore::Ssao::SsaoMode::kernelSampled)
			emberCore::Gui::DragInt("Sample count", &m_sampleCount, 1);
		else if (m_ssaoMode == emberCore::Ssao::SsaoMode::bitmaskSampled)
		{
			emberCore::Gui::DragInt("Slice count", &m_sliceCount, 1);
			emberCore::Gui::DragInt("Samples per side", &m_samplesPerSide, 1);
			emberCore::Gui::DragFloat("Sample thickness", &m_sampleThickness, 0.01f, 0.0f);
		}
		emberCore::Gui::DragFloat("Sample radius", &m_sampleRadius, 0.01f, 0.1f);
		emberCore::Gui::DragFloat("Sample bias", &m_sampleBias, 0.001f, 0.01f);
		emberCore::Gui::DragFloat("Occlusion strength", &m_occlusionStrength, 0.1f, 1.0f);

		// Temporal reconstruction parameters:
		emberCore::Gui::SeparatorText("Temporal reconstruction");
		emberCore::Gui::DragFloat("History weight", &m_temporalHistoryWeight, 0.01f, 0.1f);
		emberCore::Gui::DragFloat("Minimum depth tolerance", &m_temporalMinimumDepthTolerance, 0.001f, 0.01f);
		emberCore::Gui::DragFloat("Relative depth tolerance", &m_temporalRelativeDepthTolerance, 0.001f, 0.01f);
		emberCore::Gui::DragFloat("Minimum normal similarity", &m_temporalMinimumNormalSimilarity, 0.01f, 0.1f);
		emberCore::Gui::DragInt("Seed modulo", &m_temporalRngSeedModulo, 1);

		// Bilateral blur parameters:
		emberCore::Gui::SeparatorText("Blur and reconstruction");
		emberCore::Gui::TextUnformatted("Blur radius is measured in AO texels.");
		emberCore::Gui::DragInt("Blur radius", &m_blurRadius, 1);
		emberCore::Gui::DragFloat("Spatial weight scale", &m_blurSpatialWeightScale, 0.01f, 0.1f);
		emberCore::Gui::DragFloat("Blur minimum depth tolerance (world units)", &m_blurMinimumDepthTolerance, 0.001f, 0.01f);
		emberCore::Gui::DragFloat("Blur relative depth tolerance", &m_blurRelativeDepthTolerance, 0.001f, 0.01f);
		emberCore::Gui::DragFloat("Normal weight exponent", &m_blurNormalWeightExponent, 1.0f, 8.0f);

		SetData();
	}



	// Getters:
	emberCore::Ssao& SsaoEditorWindow::GetSsao()
	{
		return m_ssao;
	}



	// Private Methods:
	// Data synchronization:
	void SsaoEditorWindow::GetData()
	{
		// Settings:
		m_ssaoMode = m_ssao.GetSsaoMode();
		m_resolutionScale = m_ssao.GetResolutionScale();
		// Sampling parameters:
		m_sampleCount = m_ssao.GetSampleCount();
		m_sampleRadius = m_ssao.GetSampleRadius();
		m_sampleBias = m_ssao.GetSampleBias();
		m_occlusionStrength = m_ssao.GetOcclusionStrength();
		// Bitmask sampling parameters:
		m_sliceCount = m_ssao.GetSliceCount();
		m_samplesPerSide = m_ssao.GetSamplesPerSide();
		m_sampleThickness = m_ssao.GetSampleThickness();
		// Temporal reconstruction parameters:
		m_temporalHistoryWeight = m_ssao.GetTemporalHistoryWeight();
		m_temporalMinimumDepthTolerance = m_ssao.GetTemporalMinimumDepthTolerance();
		m_temporalRelativeDepthTolerance = m_ssao.GetTemporalRelativeDepthTolerance();
		m_temporalMinimumNormalSimilarity = m_ssao.GetTemporalMinimumNormalSimilarity();
		m_temporalRngSeedModulo = m_ssao.GetTemporalRngSeedModulo();
		// Bilateral blur parameters:
		m_blurRadius = m_ssao.GetBlurRadius();
		m_blurSpatialWeightScale = m_ssao.GetBlurSpatialWeightScale();
		m_blurMinimumDepthTolerance = m_ssao.GetBlurMinimumDepthTolerance();
		m_blurRelativeDepthTolerance = m_ssao.GetBlurRelativeDepthTolerance();
		m_blurNormalWeightExponent = m_ssao.GetBlurNormalWeightExponent();
	}
	void SsaoEditorWindow::SetData()
	{
		// Settings:
		m_ssao.SetSsaoMode(m_ssaoMode);
		m_ssao.SetResolutionScale(m_resolutionScale);
		// Sampling parameters:
		m_ssao.SetSampleCount(m_sampleCount);
		m_ssao.SetSampleRadius(m_sampleRadius);
		m_ssao.SetSampleBias(m_sampleBias);
		m_ssao.SetOcclusionStrength(m_occlusionStrength);
		// Bitmask sampling parameters:
		m_ssao.SetSliceCount(m_sliceCount);
		m_ssao.SetSamplesPerSide(m_samplesPerSide);
		m_ssao.SetSampleThickness(m_sampleThickness);
		// Temporal reconstruction parameters:
		m_ssao.SetTemporalHistoryWeight(m_temporalHistoryWeight);
		m_ssao.SetTemporalMinimumDepthTolerance(m_temporalMinimumDepthTolerance);
		m_ssao.SetTemporalRelativeDepthTolerance(m_temporalRelativeDepthTolerance);
		m_ssao.SetTemporalMinimumNormalSimilarity(m_temporalMinimumNormalSimilarity);
		m_ssao.SetTemporalRngSeedModulo(m_temporalRngSeedModulo);
		// Bilateral blur parameters:
		m_ssao.SetBlurRadius(m_blurRadius);
		m_ssao.SetBlurSpatialWeightScale(m_blurSpatialWeightScale);
		m_ssao.SetBlurMinimumDepthTolerance(m_blurMinimumDepthTolerance);
		m_ssao.SetBlurRelativeDepthTolerance(m_blurRelativeDepthTolerance);
		m_ssao.SetBlurNormalWeightExponent(m_blurNormalWeightExponent);
	}
}