#include "propertyWidgets.h"
#include "camera.h"
#include "entity.h"
#include "gui.h"
#include "material.h"
#include "mesh.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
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
		else if (const int* pValue = value.try_cast<int>())
		{
			int edited = *pValue;
			if (Gui::DragInt(metadata.name, &edited))
				return entt::meta_any{ClampToRange(metadata, edited)};
		}
		else if (const Int2* pValue = value.try_cast<Int2>())
		{
			Int2 edited = *pValue;
			if (Gui::DragInt2(metadata.name, &edited))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				return entt::meta_any{edited};
			}
		}
		else if (const Int3* pValue = value.try_cast<Int3>())
		{
			Int3 edited = *pValue;
			if (Gui::DragInt3(metadata.name, &edited))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				edited.z = ClampToRange(metadata, edited.z);
				return entt::meta_any{edited};
			}
		}
		else if (const uint32_t* pValue = value.try_cast<uint32_t>())
		{
			uint32_t edited = *pValue;
			if (Gui::DragUint(metadata.name, &edited))
				return entt::meta_any{ClampToRange(metadata, edited)};
		}
		else if (const Uint2* pValue = value.try_cast<Uint2>())
		{
			Uint2 edited = *pValue;
			if (Gui::DragUint2(metadata.name, &edited))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				return entt::meta_any{edited};
			}
		}
		else if (const Uint3* pValue = value.try_cast<Uint3>())
		{
			Uint3 edited = *pValue;
			if (Gui::DragUint3(metadata.name, &edited))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				edited.z = ClampToRange(metadata, edited.z);
				return entt::meta_any{edited};
			}
		}
		else if (const float* pValue = value.try_cast<float>())
		{
			float edited = *pValue;
			if (Gui::DragFloat(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
				return entt::meta_any{ClampToRange(metadata, edited)};
		}
		else if (const Float2* pValue = value.try_cast<Float2>())
		{
			Float2 edited = *pValue;
			if (Gui::DragFloat2(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				return entt::meta_any{edited};
			}
		}
		else if (const Float3* pValue = value.try_cast<Float3>())
		{
			Float3 edited = *pValue;
			if (Gui::DragFloat3(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				edited.z = ClampToRange(metadata, edited.z);
				return entt::meta_any{edited};
			}
		}
		else if (const Float4* pValue = value.try_cast<Float4>())
		{
			Float4 edited = *pValue;
			if (Gui::DragFloat4(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				edited.z = ClampToRange(metadata, edited.z);
				edited.w = ClampToRange(metadata, edited.w);
				return entt::meta_any{edited};
			}
		}
		else if (const Float2x2* pValue = value.try_cast<Float2x2>())
		{
			Float2x2 edited = *pValue;
			if (Gui::DragFloat2x2(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				for (float& entry : edited.data)
					entry = ClampToRange(metadata, entry);
				return entt::meta_any{edited};
			}
		}
		else if (const Float2x3* pValue = value.try_cast<Float2x3>())
		{
			Float2x3 edited = *pValue;
			if (Gui::DragFloat2x3(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				for (float& entry : edited.data)
					entry = ClampToRange(metadata, entry);
				return entt::meta_any{edited};
			}
		}
		else if (const Float3x2* pValue = value.try_cast<Float3x2>())
		{
			Float3x2 edited = *pValue;
			if (Gui::DragFloat3x2(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				for (float& entry : edited.data)
					entry = ClampToRange(metadata, entry);
				return entt::meta_any{edited};
			}
		}
		else if (const Float3x3* pValue = value.try_cast<Float3x3>())
		{
			Float3x3 edited = *pValue;
			if (Gui::DragFloat3x3(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				for (float& entry : edited.data)
					entry = ClampToRange(metadata, entry);
				return entt::meta_any{edited};
			}
		}
		else if (const Float4x4* pValue = value.try_cast<Float4x4>())
		{
			Float4x4 edited = *pValue;
			if (Gui::DragFloat4x4(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				for (float& entry : edited.data)
					entry = ClampToRange(metadata, entry);
				return entt::meta_any{edited};
			}
		}
		else if (const Degrees* pValue = value.try_cast<Degrees>())
		{
			float edited = pValue->value;
			if (Gui::DragFloat(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
				return entt::meta_any{Degrees(ClampToRange(metadata, edited))};
		}
		else if (const EulerDegrees* pValue = value.try_cast<EulerDegrees>())
		{
			Float3 edited = pValue->GetValue();
			if (Gui::DragFloat3(metadata.name, &edited, 0.0f, 0.0f, "%.4f"))
			{
				edited.x = ClampToRange(metadata, edited.x);
				edited.y = ClampToRange(metadata, edited.y);
				edited.z = ClampToRange(metadata, edited.z);
				return entt::meta_any{EulerDegrees(edited)};
			}
		}
		else if (const Bounds* pValue = value.try_cast<Bounds>())
		{
			Bounds edited = *pValue;
			if (DrawBounds(metadata, edited))
				return entt::meta_any{edited};
		}
		else if (const RotatedBounds* pValue = value.try_cast<RotatedBounds>())
		{
			RotatedBounds edited = *pValue;
			EulerDegrees rotation = edited.GetRotationEulerDegrees();
			if (DrawBounds(metadata, edited.localBounds, &rotation))
			{
				if (rotation != pValue->GetRotationEulerDegrees())
					edited.SetRotationEuler(rotation);
				return entt::meta_any{edited};
			}
		}
		else if (const emberCore::Mesh* pMeshHandle = value.try_cast<emberCore::Mesh>())
		{
			const emberCore::MeshResource* pMesh = pMeshHandle->Get();
			Gui::TextSelectable(metadata.name, pMesh != nullptr ? pMesh->GetName() : "None");
		}
		else if (const emberCore::Material* pMaterialHandle = value.try_cast<emberCore::Material>())
		{
			const emberCore::MaterialResource* pMaterial = pMaterialHandle->Get();
			Gui::TextSelectable(metadata.name, pMaterial != nullptr ? pMaterial->GetName() : "None");
		}
		else if (const std::vector<emberCore::Material>* pMaterials = value.try_cast<std::vector<emberCore::Material>>())
		{
			if (pMaterials->empty())
				Gui::TextSelectable(metadata.name, "None");
			else
			{
				for (size_t index = 0; index < pMaterials->size(); index++)
				{
					const emberCore::MaterialResource* pMaterial = (*pMaterials)[index].Get();
					const std::string label = metadata.name + "[" + std::to_string(index) + "]";
					Gui::TextSelectable(label, pMaterial != nullptr ? pMaterial->GetName() : "None");
				}
			}
		}
		else if (const emberEcs::ComponentHandle<emberEcs::Camera>* pCameraHandle = value.try_cast<emberEcs::ComponentHandle<emberEcs::Camera>>())
		{
			const emberEcs::Camera* pCamera = pCameraHandle->Get();
			const emberEcs::Entity* pEntity = pCamera != nullptr ? pCamera->GetEntity().Get() : nullptr;
			Gui::TextSelectable(metadata.name, pEntity != nullptr ? pEntity->GetName() : "World camera");
		}
		else if (value.type().is_enum())
			return DrawEnum(metadata, value);
		else
			Gui::TextSelectable(metadata.name, "Unsupported property type");

		return {};
	}


	// Private Methods:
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
	bool PropertyWidgets::DrawBounds(const PropertyMetadata& metadata, Bounds& value, EulerDegrees* pRotation)
	{
		Gui::TextUnformatted(metadata.name.c_str());
		Gui::PushID(metadata.name.c_str());
		const bool centerChanged = Gui::DragFloat3("Center", &value.center, 0.0f, 0.0f, "%.4f");
		const bool extentChanged = Gui::DragFloat3("Extent", &value.extent, 0.0f, 0.0f, "%.4f");
		if (extentChanged)
			value.extent = Float3::Max(value.extent, Float3::zero);

		bool rotationChanged = false;
		if (pRotation != nullptr)
		{
			Float3 angles = pRotation->GetValue();
			rotationChanged = Gui::DragFloat3("Rotation", &angles, 0.0f, 0.0f, "%.4f");
			if (rotationChanged)
				*pRotation = EulerDegrees(angles);
		}
		Gui::PopID();
		return centerChanged || extentChanged || rotationChanged;
	}
	template<typename T>
	T PropertyWidgets::ClampToRange(const PropertyMetadata& metadata, T value)
	{
		if (!metadata.range || !(metadata.range->min <= metadata.range->max))
			return value;

		double minValue = std::max(metadata.range->min, static_cast<double>(std::numeric_limits<T>::lowest()));
		double maxValue = std::min(metadata.range->max, static_cast<double>(std::numeric_limits<T>::max()));
		if constexpr (std::is_integral_v<T>)
		{
			// Restrict the bounds to integers inside the requested range.
			minValue = std::ceil(minValue);
			maxValue = std::floor(maxValue);
		}
		if (minValue > maxValue)
			return value;

		return static_cast<T>(std::clamp(static_cast<double>(value), minValue, maxValue));
	}
}