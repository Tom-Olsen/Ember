#include "hierarchyEditorWindow.h"
#include "commonGuiFlags.h"
#include "editorSelection.h"
#include "entity.h"
#include "gui.h"
#include "world.h"
#include <algorithm>
#include <string>
#include <vector>



namespace emberEditor
{
	// Easy access to emberEngine Gui:
	using Gui = emberCore::Gui;



	// Public Methods:
	// Constructor/Destructor:
	HierarchyEditorWindow::HierarchyEditorWindow()
	{
		m_name = "Hierarchy";
		m_ID = 0;
		m_windowFlags = emberCommon::GuiWindowFlags::none;
		m_wantCaptureEvents = true;
		m_nameID = m_name + "##" + std::to_string(m_ID);
	}
	HierarchyEditorWindow::~HierarchyEditorWindow()
	{

	}



	// Overrides:
	void HierarchyEditorWindow::Render()
	{
		std::vector<emberEcs::EntityHandle> roots = emberEcs::World::GetRootEntities();
		RenderEntities(roots);
	}



	// Private Methods:
	void HierarchyEditorWindow::RenderEntities(std::vector<emberEcs::EntityHandle>& entities)
	{
		for (emberEcs::EntityHandle handle : entities)
		{
			// Setup:
			emberEcs::Entity& entity = *handle.Get();
			std::vector<emberEcs::EntityHandle> children = entity.GetChildren();
			std::string guiId = std::to_string(entity.GetId());
			bool selected = EditorSelection::GetSelectedEntity() == handle;
			bool selectionRequested = false;
			bool hasChildren = !children.empty();

			// Draw selectable tree node for entity, moved indentation left if expanded:
			bool expanded = Gui::SelectableTreeNode(guiId.c_str(), entity.GetName().c_str(), selected, hasChildren, selectionRequested);
			if (selectionRequested)
				EditorSelection::SetSelectedEntity(handle);

			// Draw descendents recursively:
			if (expanded)
			{
				RenderEntities(children);
				Gui::TreePop();		// move indentation back to previous level.
			}
		}
	}
}