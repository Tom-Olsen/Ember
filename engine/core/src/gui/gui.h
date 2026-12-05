#pragma once
#include "commonGuiFlags.h"
#include "commonGuiStyle.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include <memory>



// Forward decleration:
namespace emberCore
{
	class Texture;
}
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

	private: // Members:
		static bool s_isInitialized;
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
		//static void TextV(const char* format, va_list args); 	// not sure if i want to expose this yet.
		static void Text(const char* format, ...);
		[[nodiscard]] static bool Button(const char* label, const Float2& size = Float2::zero);
		[[nodiscard]] static bool InvisibleButton(const char* strID, const Float2& size, emberCommon::GuiButtonFlags flags = emberCommon::GuiButtonFlags::none);
		[[nodiscard]] static bool Selectable(const char* label, bool selected);
		[[nodiscard]] static bool SelectableTreeNode(const char* id, const char* label, bool selected, bool hasChildren, bool& selectionRequested);
		static void TreePop();
		static void Image(const Texture& texture, const Float2& imageSize, const Float2& uv0 = Float2::zero, const Float2& uv1 = Float2::one);

		// Custom Widgets:
		static void TextSelectable(const std::string& label, const std::string& text);
		static bool Checkbox(const std::string& label, bool* value);
		static bool ColorEdit(const std::string& label, Float4* color);
		static bool InputInt(const std::string& label, int* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputInt2(const std::string& label, Int2* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputInt3(const std::string& label, Int3* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt(const std::string& label, int* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt2(const std::string& label, Int2* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragInt3(const std::string& label, Int3* value, int step = 0, int stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint(const std::string& label, uint32_t* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint2(const std::string& label, Uint2* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputUint3(const std::string& label, Uint3* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint(const std::string& label, uint32_t* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint2(const std::string& label, Uint2* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragUint3(const std::string& label, Uint3* value, uint32_t step = 0, uint32_t stepFast = 0, emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat(const std::string& label, float* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat2(const std::string& label, Float2* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat3(const std::string& label, Float3* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool InputFloat4(const std::string& label, Float4* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat(const std::string& label, float* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat2(const std::string& label, Float2* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat3(const std::string& label, Float3* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);
		static bool DragFloat4(const std::string& label, Float4* value, float step = 0.0f, float stepFast = 0.0f, const char* format = "%.3f", emberCommon::GuiInputTextFlags flags = emberCommon::GuiInputTextFlags::none);

	private: // Methods
		static bool InputIntComponents(const std::string& label, int* values, int componentCount, int step, int stepFast, emberCommon::GuiInputTextFlags flags, bool drag);
		static bool InputUintComponents(const std::string& label, uint32_t* values, int componentCount, uint32_t step, uint32_t stepFast, emberCommon::GuiInputTextFlags flags, bool drag);
		static bool InputFloatComponents(const std::string& label, float* values, int componentCount, float step, float stepFast, const char* format, emberCommon::GuiInputTextFlags flags, bool drag);

		// Delete all constructors:
		Gui() = delete;
		Gui(const Gui&) = delete;
		Gui& operator=(const Gui&) = delete;
		Gui(Gui&&) = delete;
		Gui& operator=(Gui&&) = delete;
		~Gui() = delete;
	};
}