#include "propertyWidgets.h"
#include "gui.h"
#include <algorithm>
#include <utility>
using emberCore::Gui;
using emberEcs::PropertyMetadata;



namespace emberEditor
{
	// Public Methods:
	// Property widgets:
	entt::meta_any PropertyWidgets::DrawPropertyWidget(const PropertyMetadata& metadata, const entt::meta_any& value)
	{
		if (const bool* pValue = value.try_cast<bool>())
		{
			bool edited = *pValue;
			if (Gui::Checkbox(metadata.name, &edited))
				return entt::meta_any{edited};
		}
		else if (const float* pValue = value.try_cast<float>())
		{
			float edited = *pValue;
			if (DrawFloat(metadata, edited))
				return entt::meta_any{edited};
		}
		else if (const Float3* pValue = value.try_cast<Float3>())
		{
			Float3 edited = *pValue;
			if (DrawFloat3(metadata, edited))
				return entt::meta_any{edited};
		}
		else if (const Degrees* pValue = value.try_cast<Degrees>())
		{
			float edited = pValue->value;
			if (DrawFloat(metadata, edited))
				return entt::meta_any{Degrees(edited)};
		}
		else if (const EulerDegrees* pValue = value.try_cast<EulerDegrees>())
		{
			Float3 edited = pValue->GetValue();
			if (DrawFloat3(metadata, edited))
				return entt::meta_any{EulerDegrees(edited)};
		}
		else if (value.type().is_enum())
			return DrawEnum(metadata, value);
		else
			Gui::TextSelectable(metadata.name, "Unsupported property type");

		return {};
	}


	// Private Methods:
	// Property widgets:
	entt::meta_any PropertyWidgets::DrawEnum(const PropertyMetadata& metadata, const entt::meta_any& value)
	{
		const entt::meta_type type = value.type();
		entt::meta_any editedValue;
		bool hasValues = false;

		Gui::TextUnformatted(metadata.name.c_str());
		Gui::PushID(metadata.name.c_str());
		const auto end = type.data().end();
		for (auto it = type.data().begin(); it != end; it++)
		{
			const entt::meta_data constant = (*it).second;
			const char* pName = constant.name();
			if (pName == nullptr || !constant.is_static() || !constant.is_const() || constant.type().info() != type.info())
				continue;

			entt::meta_any choice = constant.get(entt::meta_handle{});
			hasValues = true;
			if (Gui::Selectable(pName, choice == value))
				editedValue = std::move(choice);
		}
		if (!hasValues)
			Gui::TextUnformatted("No enum values registered");
		Gui::PopID();

		return editedValue;
	}
	bool PropertyWidgets::DrawFloat(const PropertyMetadata& metadata, float& value)
	{
		if (!Gui::DragFloat(metadata.name, &value, 0.0f, 0.0f, "%.4f"))
			return false;

		value = ClampToRange(metadata, value);
		return true;
	}
	bool PropertyWidgets::DrawFloat3(const PropertyMetadata& metadata, Float3& value)
	{
		if (!Gui::DragFloat3(metadata.name, &value, 0.0f, 0.0f, "%.4f"))
			return false;

		value.x = ClampToRange(metadata, value.x);
		value.y = ClampToRange(metadata, value.y);
		value.z = ClampToRange(metadata, value.z);
		return true;
	}
	float PropertyWidgets::ClampToRange(const PropertyMetadata& metadata, float value)
	{
		if (metadata.range && metadata.range->min <= metadata.range->max)
			return std::clamp(value, metadata.range->min, metadata.range->max);

		return value;
	}
}