#pragma once
#include "editorWindow.h"
#include "entityHandle.h"
#include <vector>



namespace emberEditor
{
	struct HierarchyEditorWindow : public emberCore::EditorWindow
	{
	public: // Methods:
		// Constructor/Destructor:
		HierarchyEditorWindow();
		~HierarchyEditorWindow();

		// Overrides:
		void Render() override;

	private: // Methods:
		static void RenderEntities(std::vector<emberEcs::EntityHandle>& entities);
	};
}