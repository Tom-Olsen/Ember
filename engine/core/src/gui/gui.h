#pragma once
#include "commonGuiFlags.h"
#include "commonGuiStyle.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include "resourceHandleFwd.h"
#include <memory>



// Forward decleration:
namespace emberBackendInterface
{
	class IGui;
}



namespace emberCore
{
	class EMBER_CORE_API Gui
	{
		// Friends:
		friend class EditorWindow;

	private: // Structs:
		template<typename T>
		struct NumericInputOptions
		{
			T step;
			T stepFast;
			emberCommon::GuiInputTextFlags flags;
			bool drag;
			const char* pFormat = nullptr;
		};

	private: // Members:
		static bool s_isInitialized;
		static double s_integerDragAccumulator;
		static float s_intDragSensitivityBase;
		static float s_floatDragSensitivityBase;
		static float s_dragSensitivityExponent;
		static float s_minWidgetWidth;
		static float s_labelPercentile;			// percentile of window width used for labels.
		static std::unique_ptr<emberBackendInterface::IGui> s_pIGui;
		static emberBackendInterface::IGui* GetInterfaceHandle();

	public: // Methods:
		// Initialization/Cleanup:
		static void Init(emberBackendInterface::IGui* pIGui);
		static void Clear();

		// Render Logic:
		static void Update();									// must be called in main update loop of the engine.
		static void ProcessEvent(const void* pWindowEvent);		// must be called in from sdl window.

		// Getters:
		static bool WantCaptureKeyboard();
		static bool WantCaptureMouse();
		static Float2 GetWindowSize();
		static Float2 GetContentRegionAvail();
		static Float2 GetCursorPos();       // layout cursor for widgets, relative window space.
		static Float2 GetCursorScreenPos(); // same layout cursor, absolute screen space (due to ImGuiConfigFlags_ViewportsEnable enabled => global OS-desktop space).
		static Float2 GetMousePos();        // mouse pointer, absolute screen space (due to ImGuiConfigFlags_ViewportsEnable enabled => global OS-desktop space).
		static Float2 GetMouseDragDelta(emberCommon::GuiMouseButton button = emberCommon::GuiMouseButton::left, float lockThreshold= -1.0f);
		static emberCommon::GuiStyle GetStyle();

		// Setters:
		static void SetCursorPos(const Float2& localPos);
		static void SetCursorScreenPos(const Float2& pos);
		static void ResetMouseDragDelta(emberCommon::GuiMouseButton button = emberCommon::GuiMouseButton::left);
		
		// Window management:
		static bool Begin(const char* name, bool* pOpen = nullptr, emberCommon::GuiWindowFlags flags = emberCommon::GuiWindowFlags::none);
		static void End();
		static void PushID(const char* strID);
		static void PopID();
		static void FocusCurrentWindow();
		static bool IsWindowFocused(emberCommon::GuiFocusedFlags flags = emberCommon::GuiFocusedFlags::none);
		static bool IsWindowHovered(emberCommon::GuiHoveredFlags flags = emberCommon::GuiHoveredFlags::none);

		// Disabled scopes:
		static void BeginDisabled(bool disabled = true);
		static void EndDisabled();

		// Layout:
		static void SameLine(float offsetFromStartX = 0.0f, float spacingW = -1.0f);
		static void SetNextItemWidth(float itemWidth);
		static Float2 CalcTextSize(const char* text, const char* textEnd = nullptr, bool hideTextAfterDoubleHash = false, float wrapWidth = -1.0f);

		// State checks:
		static bool IsItemActive();
		static bool IsItemActivated();
		static bool IsMouseClicked(emberCommon::GuiMouseButton button = emberCommon::GuiMouseButton::left);
		static bool IsMouseDragging(emberCommon::GuiMouseButton button = emberCommon::GuiMouseButton::left, float lockThreshold = -1.0f);

		// Widgets:
		static void TextUnformatted(const char* text, const char* textEnd = nullptr);
		static void SeparatorText(const char* label);
		static bool SeparatorCheckbox(const char* label, bool* pValue, bool isDoubleLine = false);
		//static void TextV(const char* format, va_list args); 	// not sure if i want to expose this yet.
		static void Text(const char* format, ...);
		[[nodiscard]] static bool Button(const char* label, const Float2& size = Float2::zero);
		[[nodiscard]] static bool InvisibleButton(const char* strID, const Float2& size, emberCommon::GuiButtonFlags flags = emberCommon::GuiButtonFlags::none);
		[[nodiscard]] static bool Selectable(const char* label, bool selected);
		[[nodiscard]] static bool SelectableTreeNode(const char* id, const char* label, bool selected, bool isGrayedOut, bool hasChildren, bool* pIsChecked, bool& selectionRequested);
		static void TreePop();
		static void Image(Texture texture, const Float2& imageSize, const Float2& uv0 = Float2::zero, const Float2& uv1 = Float2::one);

		// Custom Widgets:
		static void TextSelectable(const std::string& label, const std::string& text);
		static bool Checkbox(const std::string& label, bool* value);
		static bool ColorEdit(const std::string& label, Float4* color);
		static bool InputInt(const std::string& label, int* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputInt2(const std::string& label, Int2* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputInt3(const std::string& label, Int3* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt(const std::string& label, int* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt2(const std::string& label, Int2* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt3(const std::string& label, Int3* pValue, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint(const std::string& label, uint32_t* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint2(const std::string& label, Uint2* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint3(const std::string& label, Uint3* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint(const std::string& label, uint32_t* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint2(const std::string& label, Uint2* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint3(const std::string& label, Uint3* pValue, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat(const std::string& label, float* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat2(const std::string& label, Float2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat3(const std::string& label, Float3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat4(const std::string& label, Float4* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat2x2(const std::string& label, Float2x2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat2x3(const std::string& label, Float2x3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat3x2(const std::string& label, Float3x2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat3x3(const std::string& label, Float3x3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat4x4(const std::string& label, Float4x4* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat(const std::string& label, float* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat2(const std::string& label, Float2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat3(const std::string& label, Float3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat4(const std::string& label, Float4* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat2x2(const std::string& label, Float2x2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat2x3(const std::string& label, Float2x3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat3x2(const std::string& label, Float3x2* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat3x3(const std::string& label, Float3x3* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat4x4(const std::string& label, Float4x4* pValue, float step = 0.0f, float stepFast = 0.0f, const char* pFormat = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);

	private: // Methods:
		template<typename T>
		static bool InputNumericScalar(const std::string& label, T& value, const NumericInputOptions<T>& options);
		template<typename T, typename... Components>
		static bool InputNumericVector(const std::string& label, const NumericInputOptions<T>& options, Components&... components);
		template<typename Matrix>
		static bool InputNumericMatrix(const std::string& label, Matrix& value, const NumericInputOptions<float>& options);
		static void AlignNumericInputs();
		template<typename T>
		static bool InputNumericComponent(const char* pLabel, T& value, float inputWidth, float labelSpacing, const NumericInputOptions<T>& options);
		template<typename T>
		static bool DrawNumericLabel(const char* pLabel, T& value, const NumericInputOptions<T>& options);
		template<typename T>
		static bool InputNumericValue(T& value, float inputWidth, const NumericInputOptions<T>& options);

		// Delete all constructors:
		Gui() = delete;
		Gui(const Gui&) = delete;
		Gui& operator=(const Gui&) = delete;
		Gui(Gui&&) = delete;
		Gui& operator=(Gui&&) = delete;
		~Gui() = delete;
	};
}