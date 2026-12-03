#pragma once
#include "commonGuiFlags.h"
#include "editorSelection.h"
#include "editorWindow.h"
#include "entity.h"
#include "gui.h"
#include "transform.h"



namespace emberEditor
{
	struct InspectorEditorWindow : public emberCore::EditorWindow
	{
		// Easy access to emberEngine Gui:
		using Gui = emberCore::Gui;

	private: // Members:
		Float3 m_position;
		Float3 m_rotation;
		Float3 m_scale;
		Float3 m_skew;

	public: // Methods:
		InspectorEditorWindow()
		{
			m_name = "Inspector";
			m_ID = 0;
			m_windowFlags = emberCommon::GuiWindowFlags::none;
			m_wantCaptureEvents = true;
			m_nameID = m_name + "##" + std::to_string(m_ID);
		}

		void Render() override
		{
			if (EditorSelection::HasSelectedEntity())
			{
				emberEcs::Entity& entity = *EditorSelection::GetSelectedEntity().Get();
				GetData(entity);
				Gui::TextSelectable("Name", entity.GetName());
				Gui::DragFloat3("Position:", &m_position, 0, 0, "%.4f");
				Gui::DragFloat3("Rotation:", &m_rotation, 0, 0, "%.4f");
				Gui::DragFloat3("Scale:", &m_scale, 0, 0, "%.4f");
				Gui::DragFloat3("Skew:", &m_skew, 0, 0, "%.4f");
				SetData(entity);
			}
			else
				Gui::TextUnformatted("No selection");
		}

	private: // Methods:
		void GetData(const emberEcs::Entity& entity)
		{
			const emberEcs::Transform* pTransform = entity.GetTransform().Get();
			m_position = pTransform->GetPosition();
			m_rotation = pTransform->GetRotation().GetValue();
			m_scale = pTransform->GetScale();
			m_skew = pTransform->GetSkew();
		}
		void SetData(emberEcs::Entity& entity)
		{
			emberEcs::Transform* pTransform = entity.GetTransform().Get();
			pTransform->SetPosition(m_position);
			if (m_rotation != pTransform->GetRotation().GetValue())
				pTransform->SetRotation(EulerDegrees(m_rotation));
			pTransform->SetScale(m_scale);
			pTransform->SetSkew(m_skew);
		}
	};
}