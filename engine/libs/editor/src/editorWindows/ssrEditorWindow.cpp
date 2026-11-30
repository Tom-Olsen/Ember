#include "ssrEditorWindow.h"
#include "gui.h"
#include <string>



namespace emberEditor
{
	// Public Methods:
	// Constructor:
	SsrEditorWindow::SsrEditorWindow()
	{
		m_name = "Screen Space Reflections";
		m_ID = 0;
		m_windowFlags = emberCommon::GuiWindowFlags::none;
		m_wantCaptureEvents = true;
		m_nameID = m_name + "##" + std::to_string(m_ID);
	}



	// Overrides:
	void SsrEditorWindow::PreRender()
	{
		m_ssr.Dispatch();
	}
	void SsrEditorWindow::Render()
	{
		if (!m_ssr.HasEnvironmentMap())
		{
			emberCore::Gui::TextUnformatted("No environment map configured for screen-space reflections.");
			return;
		}

		using SsrMode = emberCore::Ssr::SsrMode;
		const SsrMode ssrMode = m_ssr.GetSsrMode();
		if (emberCore::Gui::Selectable("Off", ssrMode == SsrMode::off))
			m_ssr.SetSsrMode(SsrMode::off);
		if (emberCore::Gui::Selectable("Full resolution", ssrMode == SsrMode::fullResolution))
			m_ssr.SetSsrMode(SsrMode::fullResolution);
		if (emberCore::Gui::Selectable("Reflection map", ssrMode == SsrMode::reflectionMap))
			m_ssr.SetSsrMode(SsrMode::reflectionMap);
		if (emberCore::Gui::Selectable("Reflection UV map", ssrMode == SsrMode::reflectionUVMap))
			m_ssr.SetSsrMode(SsrMode::reflectionUVMap);
	}



	// Getters:
	emberCore::Ssr& SsrEditorWindow::GetSsr()
	{
		return m_ssr;
	}
}