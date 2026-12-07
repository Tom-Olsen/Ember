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
		static entt::meta_any DrawEnum(const emberEcs::PropertyMetadata& metadata, const entt::meta_any& value);
		static bool DrawBounds(const emberEcs::PropertyMetadata& metadata, emberMath::Bounds& value, emberMath::EulerDegrees* pRotation = nullptr);
		template<typename T>
		static T ClampToRange(const emberEcs::PropertyMetadata& metadata, T value);

		// Delete all constructors:
		PropertyWidgets() = delete;
		PropertyWidgets(const PropertyWidgets&) = delete;
		PropertyWidgets& operator=(const PropertyWidgets&) = delete;
		PropertyWidgets(PropertyWidgets&&) = delete;
		PropertyWidgets& operator=(PropertyWidgets&&) = delete;
		~PropertyWidgets() = delete;
	};
}