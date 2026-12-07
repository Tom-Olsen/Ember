#pragma once
#include "emberMath.h"
#include "propertyMetadata.h"
#include <entt/meta/meta.hpp>



namespace emberEditor
{
	class PropertyWidgets
	{
	public: // Methods:
		// Property widgets:
		static entt::meta_any DrawPropertyWidget(const emberEcs::PropertyMetadata& metadata, const entt::meta_any& value);

	private: // Methods:
		// Property widgets:
		static entt::meta_any DrawEnum(const emberEcs::PropertyMetadata& metadata, const entt::meta_any& value);
		static bool DrawFloat(const emberEcs::PropertyMetadata& metadata, float& value);
		static bool DrawFloat3(const emberEcs::PropertyMetadata& metadata, emberMath::Float3& value);
		static float ClampToRange(const emberEcs::PropertyMetadata& metadata, float value);

		// Delete all constructors:
		PropertyWidgets() = delete;
		PropertyWidgets(const PropertyWidgets&) = delete;
		PropertyWidgets& operator=(const PropertyWidgets&) = delete;
		PropertyWidgets(PropertyWidgets&&) = delete;
		PropertyWidgets& operator=(PropertyWidgets&&) = delete;
		~PropertyWidgets() = delete;
	};
}