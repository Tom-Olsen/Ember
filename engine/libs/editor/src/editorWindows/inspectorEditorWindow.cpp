#include "inspectorEditorWindow.h"
#include "commonGuiFlags.h"
#include "component.h"
#include "componentHandle.h"
#include "editorSelection.h"
#include "entity.h"
#include "gui.h"
#include "propertyMetadata.h"
#include "propertyWidgets.h"
#include "reflection.h"
#include <entt/meta/meta.hpp>
#include <string>
#include <utility>
using emberCore::Gui;
using namespace emberEcs;



namespace emberEditor
{
	// Public Methods:
	// Constructor:
	InspectorEditorWindow::InspectorEditorWindow()
	{
		m_name = "Inspector";
		m_ID = 0;
		m_windowFlags = emberCommon::GuiWindowFlags::none;
		m_wantCaptureEvents = true;
		m_nameID = m_name + "##" + std::to_string(m_ID);
	}



	// Overrides:
	void InspectorEditorWindow::Render()
	{
		const EntityHandle handle = EditorSelection::GetSelectedEntity();
		Entity* pEntity = handle.Get();
		if (pEntity == nullptr)
		{
			Gui::TextUnformatted("No selection");
			return;
		}

		// Draw header with entity name and toggle:
		bool isEnabled = pEntity->GetIsEnabled();
		if (Gui::SeparatorCheckbox(pEntity->GetName().c_str(), &isEnabled, true))
			pEntity->SetIsEnabled(isEnabled);

		// Resolve the entity again because enabling or disabling it can run lifecycle callbacks:
		pEntity = handle.Get();
		if (pEntity == nullptr)
			return;

		for (const ComponentHandle<Component>& component : pEntity->GetComponents())
			RenderComponent(component);
	}



	// Private Methods:
	// Reflection:
	void InspectorEditorWindow::RenderComponent(const ComponentHandle<Component>& component)
	{
		// Invalid component:
		Component* pComponent = component.Get();
		if (pComponent == nullptr)
			return;

		const std::string componentId = std::to_string(pComponent->GetId());
		Gui::PushID(componentId.c_str());

		// Draw header with component name:
		const char* pClassName = pComponent->GetClassName().data();
		if (pComponent->CanDisable())
		{
			bool isEnabled = pComponent->GetIsEnabled();
			if (Gui::SeparatorCheckbox(pClassName, &isEnabled))
				pComponent->SetIsEnabled(isEnabled);
		}
		else
			Gui::SeparatorText(pClassName);

		// Resolve the component again because enabling or disabling it can run lifecycle callbacks:
		entt::meta_any metaInstance = component.GetComponentAsMeta();
		if (metaInstance)
		{
			// Draw each property:
			const ReflectionType type = Reflection::GetType(metaInstance.type().info());
			for (const ReflectionProperty& property : type.GetProperties())
			{
				const PropertyMetadata* pMetadata = property.GetMetadata();
				if (pMetadata != nullptr && pMetadata->inspectable)
					RenderProperty(metaInstance, property, *pMetadata);
			}
		}

		Gui::PopID();
	}
	void InspectorEditorWindow::RenderProperty(entt::meta_any& metaInstance, const ReflectionProperty& property, const PropertyMetadata& metadata)
	{
		// Read property value via getter:
		const entt::meta_any value = property.Getter(metaInstance);
		if (!value)
		{
			Gui::TextSelectable(metadata.name, "Unavailable");
			return;
		}

		// Draw property widget:
		Gui::BeginDisabled(metadata.readOnly);
		entt::meta_any editedValue = PropertyWidgets::DrawPropertyWidget(metadata, value);
		Gui::EndDisabled();

		// Write back property value via setter:
		if (!metadata.readOnly && editedValue && editedValue != value)
			property.Setter(metaInstance, std::move(editedValue));
	}
}