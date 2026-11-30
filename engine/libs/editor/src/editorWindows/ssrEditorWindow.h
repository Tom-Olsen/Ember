#pragma once
#include "editorWindow.h"
#include "ssr.h"



namespace emberEditor
{
	class SsrEditorWindow : public emberCore::EditorWindow
	{
	private: // Members:
		emberCore::Ssr m_ssr;

	public: // Methods:
		// Constructor:
		SsrEditorWindow();

		// Overrides:
		void PreRender() override;
		void Render() override;

		// Getters:
		emberCore::Ssr& GetSsr();
	};
}