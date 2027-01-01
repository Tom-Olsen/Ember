#include "hierarchyEditorWindow.h"
#include "commonGuiFlags.h"
#include "editorSelection.h"
#include "entity.h"
#include "gui.h"
#include "scene.h"
#include "sceneHandle.h"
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
		// Draw each scene:
		for (emberEcs::SceneHandle sceneHandle : emberEcs::World::GetScenes())
		{
			// Skip scenes destroyed by callbacks of a toggle:
			if (sceneHandle.Get() == nullptr)
				continue;

			// Setup:
			emberEcs::Scene& scene = *sceneHandle.Get();
			std::vector<emberEcs::EntityHandle> roots = scene.GetRootEntities();		// also contains inactive ones.
			std::string guiId = "scene" + std::to_string(std::hash<emberEcs::SceneHandle>{}(sceneHandle));
			bool isEnabled = scene.GetIsEnabled();
			bool selectionRequested = false;	// scenes can't be selected yet.

			// Draw tree node with toggle for scene:
			bool expanded = Gui::SelectableTreeNode(guiId.c_str(), scene.GetName().c_str(), false, !isEnabled, !roots.empty(), &isEnabled, selectionRequested);
			if (isEnabled != scene.GetIsEnabled())
				scene.SetIsEnabled(isEnabled);

			// Draw all its entities:
			if (expanded)
			{
				RenderEntities(roots);
				Gui::TreePop();
			}
		}
	}



	// Private Methods:
	void HierarchyEditorWindow::RenderEntities(std::vector<emberEcs::EntityHandle>& entities)
	{
		for (emberEcs::EntityHandle handle : entities)
		{
			// Skip entities destroyed by callbacks of a toggle:
			if (handle.Get() == nullptr)
				continue;

			// Setup:
			emberEcs::Entity& entity = *handle.Get();
			std::vector<emberEcs::EntityHandle> children = entity.GetChildren();
			std::string guiId = std::to_string(entity.GetId());
			bool selected = EditorSelection::GetSelectedEntity() == handle;
			bool isEnabled = entity.GetIsEnabled();
			bool selectionRequested = false;
			bool hasChildren = !children.empty();

			// Draw selectable tree node with toggle for entity, moved indentation left if expanded:
			bool expanded = Gui::SelectableTreeNode(guiId.c_str(), entity.GetName().c_str(), selected, !entity.GetIsActive(), hasChildren, &isEnabled, selectionRequested);
			if (selectionRequested)
				EditorSelection::SetSelectedEntity(handle);
			if (isEnabled != entity.GetIsEnabled())
				entity.SetIsEnabled(isEnabled);

			// Draw descendents recursively:
			if (expanded)
			{
				RenderEntities(children);
				Gui::TreePop();		// move indentation back to previous level.
			}
		}
	}
}