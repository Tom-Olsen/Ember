#pragma once
#include "editorWindow.h"
#include "component.h"
#include "componentHandle.h"
#include "propertyMetadata.h"
#include "reflectionProperty.h"



namespace emberEditor
{
	class InspectorEditorWindow : public emberCore::EditorWindow
	{
	public: // Methods:
		// Constructor:
		InspectorEditorWindow();

		// Overrides:
		void Render() override;

	private: // Methods:
		// Reflection:
		static void RenderComponent(const emberEcs::ComponentHandle<emberEcs::Component>& component);
		static void RenderProperty(entt::meta_any& metaInstance, const emberEcs::ReflectionProperty& property, const emberEcs::PropertyMetadata& metadata);
	};
}