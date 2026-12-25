#include "viewportEditorWindow.h"
#include "commonGuiFlags.h"
#include "editor.h"
#include "editorSelection.h"
#include "emberTime.h"
#include "entity.inl"
#include "eventSystem.h"
#include "gui.h"
#include "handleContext.h"
#include "meshRenderer.h"
#include "renderer.h"
#include "texture2d.h"
#include "transform.h"



namespace emberEditor
{
    // Easy access to emberEngine Gui:
    using Gui = emberCore::Gui;
	using namespace emberEcs;


    
    // Public Methods:
    // Constructor:
	ViewportEditorWindow::ViewportEditorWindow()
	{
        m_name = "Viewport";
        m_ID = 0;
        m_windowFlags = emberCommon::GuiWindowFlags::noCollapse | emberCommon::GuiWindowFlags::noScrollbar | emberCommon::GuiWindowFlags::noScrollWithMouse;
        m_wantCaptureEvents = false;
        m_nameID = m_name + "##" + std::to_string(m_ID);
	}

    // Overrides:
    void ViewportEditorWindow::PreRender()
    {
        // Viewport unavailable:
        if (!m_isOpen || HandleContext::GetCamera() == nullptr)
        {
			m_transformHandleTarget.SetTransform({});
            m_transformHandle.ClearTarget();
            HandleContext::SetViewPortIsHovered(false);
            return;
        }

        // Update global handle context:
        HandleContext::SetViewportSize(m_imageSize);
        HandleContext::SetViewportMousePos(m_viewportMousePos);
        HandleContext::SetViewportMousePos01(m_viewportMousePos01);
        HandleContext::SetViewPortIsHovered(m_isOpen && m_isHovered && m_isMouseInsideViewport);
		m_transformHandle.ConsumeModeHotkeys();

        // Update and draw transform handle:
        if (EditorSelection::HasSelectedEntity())
        {
            Entity& selected = *EditorSelection::GetSelectedEntity().Get();
			const ComponentHandle<Transform> transform = selected.GetTransform();
			for (ComponentHandle<MeshRenderer> renderer : selected.GetComponents<MeshRenderer>())
			{
				MeshRenderer* pMeshRenderer = renderer.Get();
				if (!pMeshRenderer->GetIsActive())
					continue;
				const emberCore::MeshResource* pMesh = pMeshRenderer->GetMesh().Get();
				if (pMesh != nullptr)
					emberCore::Renderer::DrawOutline(transform->GetLocalToWorldMatrix(), *pMesh);
			}

			m_transformHandleTarget.SetTransform(transform);
			m_transformHandle.SetTarget(&m_transformHandleTarget);
			m_transformHandle.Update();
			m_transformHandle.Draw();
        }
        else
        {
			m_transformHandleTarget.SetTransform({});
            m_transformHandle.ClearTarget();
        }

		if (m_isHovered
			&& m_isMouseInsideViewport
			&& !m_transformHandle.GetIsDragging()
			&& emberCore::EventSystem::MouseDown(emberCommon::Input::MouseButton::Left))
		{
			EditorSelection::SelectEntityByMouse();
			emberCore::EventSystem::ConsumeMouseButton(emberCommon::Input::MouseButton::Left);
		}
    }
    void ViewportEditorWindow::Render()
    {
        // Prepare render texture:
        emberCore::Texture2d finalRenderTexture = emberCore::Renderer::GetFinalRenderTexture();
        emberCore::Texture2d gizmoTexture = emberCore::Renderer::GetGizmoTexture();

        // Get imgui window:
        const Float2 windowSize = Gui::GetContentRegionAvail();

        // Texture and window aspect ratios:
        const float textureAspect = (float)finalRenderTexture.GetWidth() / (float)finalRenderTexture.GetHeight();
        const float windowAspect = windowSize.x / windowSize.y;

        if (windowAspect > textureAspect)
        {
            // Window is wider than texture aspect ratio -> letterboxing:
            m_imageSize.y = windowSize.y;
            m_imageSize.x = m_imageSize.y * textureAspect;
        }
        else
        {
            // Window is taller than texture aspect ratio -> pillarboxing:
            m_imageSize.x = windowSize.x;
            m_imageSize.y = m_imageSize.x / textureAspect;
        }

        // Center the image in the window:
        Float2 cursorPos = Gui::GetCursorPos();
        Float2 offset = 0.5f * (windowSize - m_imageSize);
        Gui::SetCursorPos(cursorPos + offset);
        m_imageTopLeft = Gui::GetCursorScreenPos();

        // Compute viewport-local mouse coordinates:
        m_viewportMousePos = Gui::GetMousePos() - m_imageTopLeft;
        if (m_imageSize.x > 0.0f && m_imageSize.y > 0.0f)
            m_viewportMousePos01 = m_viewportMousePos / m_imageSize;
        else
            m_viewportMousePos01 = Float2::zero;
        m_isMouseInsideViewport =
            m_viewportMousePos01.x >= 0.0f && m_viewportMousePos01.x <= 1.0f &&
            m_viewportMousePos01.y >= 0.0f && m_viewportMousePos01.y <= 1.0f;

        // Composit render and gizmo textures:
        Gui::Image(finalRenderTexture, m_imageSize); // draw final render texture.
        Gui::SetCursorPos(cursorPos + offset);     // recenter cursor.
        Gui::Image(gizmoTexture, m_imageSize);  // draw gizmo texture on top (alpha blended).
    }
}