#include "gui.h"
#include "commonGuiFlags.h"
#include "editor.h"
#include "emberMath.h"
#include "iGui.h"
#include "logger.h"
#include "texture2d.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>



namespace emberCore
{
	// Static members:
	bool Gui::s_isInitialized = false;
	double Gui::s_integerDragAccumulator = 0.0;
	float Gui::s_intDragSensitivityBase = 0.1f;
	float Gui::s_floatDragSensitivityBase = 0.01f;
	float Gui::s_dragSensitivityExponent = 1.5f;
	float Gui::s_minWidgetWidth = 50.0f;
	float Gui::s_labelPercentile = 0.4f;			// percentile of window width used for labels.
	std::unique_ptr<emberBackendInterface::IGui> Gui::s_pIGui;
	emberBackendInterface::IGui* Gui::GetInterfaceHandle()
	{
		return s_pIGui.get();
	}



	// Public methods:
	// Initialization/Cleanup:
	void Gui::Init(emberBackendInterface::IGui* pIGui)
	{
		if (s_isInitialized)
			return;
		s_isInitialized = true;

		s_pIGui = std::unique_ptr<emberBackendInterface::IGui>(pIGui);
	}
	void Gui::Clear()
	{
		s_pIGui.reset();
		s_isInitialized = false;
	}



	// Render Logic:
	void Gui::Update()
	{
		s_pIGui->Update();
	}
	void Gui::ProcessEvent(const void* pEvent)
	{
		s_pIGui->ProcessEvent(pEvent);
	}



	// Getters:
	bool Gui::WantCaptureKeyboard()
	{
		return s_pIGui->WantCaptureKeyboard();
	}
	bool Gui::WantCaptureMouse()
	{
		return s_pIGui->WantCaptureMouse();
	}
	Float2 Gui::GetWindowSize()
	{
		return s_pIGui->GetWindowSize();
	}
	Float2 Gui::GetContentRegionAvail()
	{
		return s_pIGui->GetContentRegionAvail();
	}
	Float2 Gui::GetCursorPos()
	{
		return s_pIGui->GetCursorPos();
	}
	Float2 Gui::GetCursorScreenPos()
	{
		return s_pIGui->GetCursorScreenPos();
	}
	Float2 Gui::GetMousePos()
	{
		return s_pIGui->GetMousePos();
	}
	Float2 Gui::GetMouseDragDelta(emberCommon::GuiMouseButton button, float lockThreshold)
	{
		return s_pIGui->GetMouseDragDelta(button, lockThreshold);
	}
	emberCommon::GuiStyle Gui::GetStyle()
	{
		return s_pIGui->GetStyle();
	}



	// Setters:
	void Gui::SetCursorPos(const Float2& localPos)
	{
		s_pIGui->SetCursorPos(localPos);
	}
	void Gui::SetCursorScreenPos(const Float2& pos)
	{
		s_pIGui->SetCursorScreenPos(pos);
	}
	void Gui::ResetMouseDragDelta(emberCommon::GuiMouseButton button)
	{
		s_pIGui->ResetMouseDragDelta(button);
	}



	// Window management:
	bool Gui::Begin(const char* name, bool* pOpen, emberCommon::GuiWindowFlags flags)
	{
		return s_pIGui->Begin(name, pOpen, flags);
	}
	void Gui::End()
	{
		s_pIGui->End();
	}
	void Gui::PushID(const char* strId)
	{
		s_pIGui->PushID(strId);
	}
	void Gui::PopID()
	{
		s_pIGui->PopID();
	}
	void Gui::FocusCurrentWindow()
	{
		s_pIGui->FocusCurrentWindow();
	}
	bool Gui::IsWindowFocused(emberCommon::GuiFocusedFlags flags)
	{
		return s_pIGui->IsWindowFocused(flags);
	}
	bool Gui::IsWindowHovered(emberCommon::GuiHoveredFlags flags)
	{
		return s_pIGui->IsWindowHovered(flags);
	}



	// Disabled scopes:
	void Gui::BeginDisabled(bool disabled)
	{
		s_pIGui->BeginDisabled(disabled);
	}
	void Gui::EndDisabled()
	{
		s_pIGui->EndDisabled();
	}



	// Layout:
	void Gui::SameLine(float offsetFromStartX, float spacingW)
	{
		s_pIGui->SameLine(offsetFromStartX, spacingW);
	}
	void Gui::SetNextItemWidth(float itemWidth)
	{
		s_pIGui->SetNextItemWidth(itemWidth);
	}
	Float2 Gui::CalcTextSize(const char* text, const char* textEnd, bool hideTextAfterDoubleHash, float wrapWidth)
	{
		return s_pIGui->CalcTextSize(text, textEnd, hideTextAfterDoubleHash, wrapWidth);
	}



	// State checks:
	bool Gui::IsItemActive()
	{
		return s_pIGui->IsItemActive();
	}
	bool Gui::IsItemActivated()
	{
		return s_pIGui->IsItemActivated();
	}
	bool Gui::IsMouseClicked(emberCommon::GuiMouseButton button)
	{
		return s_pIGui->IsMouseClicked(button);
	}
	bool Gui::IsMouseDragging(emberCommon::GuiMouseButton button, float lockThreshold)
	{
		return s_pIGui->IsMouseDragging(button, lockThreshold);
	}



	// Basic Widgets:
	void Gui::TextUnformatted(const char* text, const char* textEnd)
	{
		return s_pIGui->TextUnformatted(text, textEnd);
	}
	void Gui::SeparatorText(const char* label)
	{
		s_pIGui->SeparatorText(label);
	}
	bool Gui::SeparatorCheckbox(const char* label, bool* pValue, bool isDoubleLine)
	{
		return s_pIGui->SeparatorCheckbox(label, pValue, isDoubleLine);
	}
	//void TextV(const char* format, va_list args); 	// not sure if i want to expose this yet.
	void Gui::Text(const char* format, ...)
	{
		va_list args;
		va_start(args, format);
		s_pIGui->TextV(format, args); // forward via TextV, which accepts va_list
		va_end(args);
	}
	bool Gui::Button(const char* label, const Float2& size)
	{
		return s_pIGui->Button(label, size);
	}
	bool Gui::InvisibleButton(const char* strID, const Float2& size, emberCommon::GuiButtonFlags flags)
	{
		return s_pIGui->InvisibleButton(strID, size, flags);
	}
	bool Gui::Selectable(const char* label, bool selected)
	{
		return s_pIGui->Selectable(label, selected);
	}
	bool Gui::SelectableTreeNode(const char* id, const char* label, bool selected, bool isGrayedOut, bool hasChildren, bool* pIsChecked, bool& selectionRequested)
	{
		return s_pIGui->SelectableTreeNode(id, label, selected, isGrayedOut, hasChildren, pIsChecked, selectionRequested);
	}
	void Gui::TreePop()
	{
		s_pIGui->TreePop();
	}
	void Gui::Image(Texture texture, const Float2& imageSize, const Float2& uv0, const Float2& uv1)
	{
		if (!texture.IsValidAndNotEmpty())
		{
			LOG_WARN("Gui::Image(...) failed. Texture is empty or expired.");
			return;
		}
		s_pIGui->Image(texture->GetInterfaceHandle(), imageSize, uv0, uv1);
	}



	// Custom Widgets:
	void Gui::TextSelectable(const std::string& label, const std::string& text)
	{
		TextUnformatted(label.c_str());
		SameLine();
		Float2 cursorPos = GetCursorPos();
		cursorPos.x = math::Max(cursorPos.x, s_labelPercentile * Editor::GetWindowWidth());
		SetCursorPos(cursorPos);

		float inputWidth = math::Max(Editor::GetRemainingWidth() - Editor::GetSpacingX(), s_minWidgetWidth);
		SetNextItemWidth(inputWidth);
		PushID(label.c_str());
		s_pIGui->TextSelectable("##value", text.c_str());
		PopID();
	}
	bool Gui::Checkbox(const std::string& label, bool* value)
	{
		// Draw label:
		TextUnformatted(label.c_str());

		// Move cursor to label|fields seperator:
		Gui::SameLine();
		Float2 cursorPos = Gui::GetCursorPos();
		cursorPos.x = math::Max(cursorPos.x, s_labelPercentile * Editor::GetWindowWidth());
		Gui::SetCursorPos(cursorPos);

		bool changed = false;
		Gui::PushID(label.c_str());
		{
			// Clamp input width:
			float inputWidth = Editor::GetRemainingWidth() - Editor::GetSpacingX();
			inputWidth = math::Max(inputWidth, s_minWidgetWidth);

			// Draw input field:
			Gui::SetNextItemWidth(inputWidth);
			changed = s_pIGui->Checkbox(("##" + label).c_str(), value);
		}
		Gui::PopID();
		return changed;
	}
	bool Gui::ColorEdit(const std::string& label, Float4* color)
	{
		// Draw label:
		TextUnformatted(label.c_str());

		// Move cursor to label|fields seperator:
		Gui::SameLine();
		Float2 cursorPos = Gui::GetCursorPos();
		cursorPos.x = math::Max(cursorPos.x, s_labelPercentile * Editor::GetWindowWidth());
		Gui::SetCursorPos(cursorPos);

		bool changed = false;
		Gui::PushID(label.c_str());
		{
			// Clamp input width:
			float inputWidth = Editor::GetRemainingWidth() - Editor::GetSpacingX();
			inputWidth = math::Max(inputWidth, s_minWidgetWidth);

			// Draw color swatch (opens picker popup on click):
			Gui::SetNextItemWidth(inputWidth);
			changed = s_pIGui->ColorEdit(("##" + label).c_str(), &color->x);
		}
		Gui::PopID();
		return changed;
	}
	bool Gui::InputInt(const std::string& label, int* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<int>{step, stepFast, flags, false});
	}
	bool Gui::InputInt2(const std::string& label, Int2* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<int>{step, stepFast, flags, false}, pValue->x, pValue->y);
	}
	bool Gui::InputInt3(const std::string& label, Int3* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<int>{step, stepFast, flags, false}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::DragInt(const std::string& label, int* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<int>{step, stepFast, flags, true});
	}
	bool Gui::DragInt2(const std::string& label, Int2* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<int>{step, stepFast, flags, true}, pValue->x, pValue->y);
	}
	bool Gui::DragInt3(const std::string& label, Int3* pValue, int step, int stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<int>{step, stepFast, flags, true}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::InputUint(const std::string& label, uint32_t* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<uint32_t>{step, stepFast, flags, false});
	}
	bool Gui::InputUint2(const std::string& label, Uint2* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<uint32_t>{step, stepFast, flags, false}, pValue->x, pValue->y);
	}
	bool Gui::InputUint3(const std::string& label, Uint3* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<uint32_t>{step, stepFast, flags, false}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::DragUint(const std::string& label, uint32_t* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<uint32_t>{step, stepFast, flags, true});
	}
	bool Gui::DragUint2(const std::string& label, Uint2* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<uint32_t>{step, stepFast, flags, true}, pValue->x, pValue->y);
	}
	bool Gui::DragUint3(const std::string& label, Uint3* pValue, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<uint32_t>{step, stepFast, flags, true}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::InputFloat(const std::string& label, float* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::InputFloat2(const std::string& label, Float2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, false, pFormat}, pValue->x, pValue->y);
	}
	bool Gui::InputFloat3(const std::string& label, Float3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, false, pFormat}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::InputFloat4(const std::string& label, Float4* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, false, pFormat}, pValue->x, pValue->y, pValue->z, pValue->w);
	}
	bool Gui::InputFloat2x2(const std::string& label, Float2x2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::InputFloat2x3(const std::string& label, Float2x3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::InputFloat3x2(const std::string& label, Float3x2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::InputFloat3x3(const std::string& label, Float3x3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::InputFloat4x4(const std::string& label, Float4x4* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, false, pFormat});
	}
	bool Gui::DragFloat(const std::string& label, float* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericScalar(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}
	bool Gui::DragFloat2(const std::string& label, Float2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, true, pFormat}, pValue->x, pValue->y);
	}
	bool Gui::DragFloat3(const std::string& label, Float3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, true, pFormat}, pValue->x, pValue->y, pValue->z);
	}
	bool Gui::DragFloat4(const std::string& label, Float4* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericVector(label, NumericInputOptions<float>{step, stepFast, flags, true, pFormat}, pValue->x, pValue->y, pValue->z, pValue->w);
	}
	bool Gui::DragFloat2x2(const std::string& label, Float2x2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}
	bool Gui::DragFloat2x3(const std::string& label, Float2x3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}
	bool Gui::DragFloat3x2(const std::string& label, Float3x2* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}
	bool Gui::DragFloat3x3(const std::string& label, Float3x3* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}
	bool Gui::DragFloat4x4(const std::string& label, Float4x4* pValue, float step, float stepFast, const char* pFormat, emberCommon::GuiInputTextFlags flags)
	{
		return InputNumericMatrix(label, *pValue, NumericInputOptions<float>{step, stepFast, flags, true, pFormat});
	}



	// Private Methods:
	template<typename T>
	bool Gui::InputNumericScalar(const std::string& label, T& value, const NumericInputOptions<T>& options)
	{
		PushID(label.c_str());
		const bool dragged = DrawNumericLabel(label.c_str(), value, options);
		AlignNumericInputs();
		const float remainingWidth = GetWindowSize().x - GetCursorPos().x;
		const float inputWidth = math::Max(remainingWidth - GetStyle().itemSpacing.x, s_minWidgetWidth);
		const bool edited = InputNumericValue(value, inputWidth, options);
		PopID();
		return dragged || edited;
	}
	template<typename T, typename... Components>
	bool Gui::InputNumericVector(const std::string& label, const NumericInputOptions<T>& options, Components&... components)
	{
		static constexpr const char* axisLabels[] = { "X", "Y", "Z", "W" };
		constexpr uint32_t componentCount = sizeof...(Components);
		T* const pComponents[] = {&components...};

		PushID(label.c_str());
		TextUnformatted(label.c_str());
		AlignNumericInputs();
		const float remainingWidth = GetWindowSize().x - GetCursorPos().x;
		float inputWidth = remainingWidth - GetStyle().itemSpacing.x * (2 * componentCount - 1);
		for (uint32_t index = 0; index < componentCount; index++)
			inputWidth -= CalcTextSize(axisLabels[index]).x;
		inputWidth = math::Max(inputWidth / componentCount, s_minWidgetWidth);

		bool changed = false;
		for (uint32_t index = 0; index < componentCount; index++)
		{
			if (index > 0)
				SameLine();
			changed |= InputNumericComponent(axisLabels[index], *pComponents[index], inputWidth, -1.0f, options);
		}
		PopID();
		return changed;
	}
	template<typename Matrix>
	bool Gui::InputNumericMatrix(const std::string& label, Matrix& value, const NumericInputOptions<float>& options)
	{
		static constexpr const char* cellLabels[4][4] =
		{
			{ "xx", "xy", "xz", "xw" },
			{ "yx", "yy", "yz", "yw" },
			{ "zx", "zy", "zz", "zw" },
			{ "wx", "wy", "wz", "ww" }
		};
		constexpr uint32_t rowCount = decltype(value.GetColumn(0))::size;
		constexpr uint32_t columnCount = decltype(value.GetRow(0))::size;
		float labelWidths[rowCount][columnCount];
		float maxLabelWidth = 0.0f;
		for (uint32_t row = 0; row < rowCount; row++)
		{
			for (uint32_t column = 0; column < columnCount; column++)
			{
				labelWidths[row][column] = CalcTextSize(cellLabels[row][column]).x;
				maxLabelWidth = math::Max(maxLabelWidth, labelWidths[row][column]);
			}
		}

		PushID(label.c_str());
		TextUnformatted(label.c_str());
		const float spacing = GetStyle().itemSpacing.x;
		const float gridWidth = GetContentRegionAvail().x;
		const float inputWidth = math::Max((gridWidth - spacing * (2 * columnCount - 1)) / columnCount - maxLabelWidth, 1.0f);
		bool changed = false;
		for (uint32_t row = 0; row < rowCount; row++)
		{
			for (uint32_t column = 0; column < columnCount; column++)
			{
				if (column > 0)
					SameLine();
				const float labelSpacing = spacing + maxLabelWidth - labelWidths[row][column];
				changed |= InputNumericComponent(cellLabels[row][column], value[Index2{row, column}], inputWidth, labelSpacing, options);
			}
		}
		PopID();
		return changed;
	}
	void Gui::AlignNumericInputs()
	{
		SameLine();
		Float2 cursorPos = GetCursorPos();
		cursorPos.x = math::Max(cursorPos.x, s_labelPercentile * GetWindowSize().x);
		SetCursorPos(cursorPos);
	}
	template<typename T>
	bool Gui::InputNumericComponent(const char* pLabel, T& value, float inputWidth, float labelSpacing, const NumericInputOptions<T>& options)
	{
		PushID(pLabel);
		const bool dragged = DrawNumericLabel(pLabel, value, options);
		SameLine(0.0f, labelSpacing);
		const bool edited = InputNumericValue(value, inputWidth, options);
		PopID();
		return dragged || edited;
	}
	template<typename T>
	bool Gui::DrawNumericLabel(const char* pLabel, T& value, const NumericInputOptions<T>& options)
	{
		bool dragging = false;
		if (options.drag && !emberCommon::HasFlag(options.flags, emberCommon::GuiInputTextFlags::readOnly))
		{
			const Float2 cursorPos = GetCursorScreenPos();
			static_cast<void>(InvisibleButton("##Drag", CalcTextSize(pLabel)));
			if constexpr (std::is_integral_v<T>)
			{
				// Only one widget can own the active drag. Start from that value when its label is pressed.
				if (IsItemActivated())
					s_integerDragAccumulator = static_cast<double>(value);
			}
			dragging = IsItemActive() && IsMouseDragging(emberCommon::GuiMouseButton::left);
			SetCursorScreenPos(cursorPos);
		}
		TextUnformatted(pLabel);

		if (dragging)
		{
			const double deltaX = GetMouseDragDelta(emberCommon::GuiMouseButton::left).x;
			const double sensitivity = std::is_integral_v<T> ? s_intDragSensitivityBase : s_floatDragSensitivityBase;
			const double delta = std::copysign(sensitivity * std::pow(std::abs(deltaX), s_dragSensitivityExponent), deltaX);
			if constexpr (std::is_integral_v<T>)
			{
				const double minValue = static_cast<double>(std::numeric_limits<T>::lowest());
				const double maxValue = static_cast<double>(std::numeric_limits<T>::max());
				s_integerDragAccumulator = std::clamp(s_integerDragAccumulator + delta, minValue, maxValue);
				value = static_cast<T>(std::round(s_integerDragAccumulator));
			}
			else
				value += static_cast<T>(delta);
			ResetMouseDragDelta(emberCommon::GuiMouseButton::left);
		}
		return dragging;
	}
	template<typename T>
	bool Gui::InputNumericValue(T& value, float inputWidth, const NumericInputOptions<T>& options)
	{
		SetNextItemWidth(inputWidth);
		if constexpr (std::is_same_v<T, int>)
			return s_pIGui->InputInt("##Input", &value, options.step, options.stepFast, options.flags);
		else if constexpr (std::is_same_v<T, uint32_t>)
			return s_pIGui->InputUint("##Input", &value, options.step, options.stepFast, options.flags);
		else
		{
			static_assert(std::is_same_v<T, float>);
			return s_pIGui->InputFloat("##Input", &value, options.step, options.stepFast, options.pFormat, options.flags);
		}
	}
}