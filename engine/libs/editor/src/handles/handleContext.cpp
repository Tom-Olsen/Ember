#include "handleContext.h"
#include "camera.h"
#include "eventSystem.h"
#include "transform.h"



namespace emberEditor
{
    // Static members:
    // Management:
    bool HandleContext::s_isInitialized;
    // Sizing:
    float HandleContext::s_globalHandleScale;
	float HandleContext::s_screenSizeInPixels;
    // Viewport:
	emberEcs::ComponentHandle<emberEcs::Camera> HandleContext::s_camera;
	Float2 HandleContext::s_viewportSize;
	Float2 HandleContext::s_viewportMousePos;
	Float2 HandleContext::s_viewportMousePos01;
	bool HandleContext::s_viewPortIsHovered;
    // Settings:
	CoordinateSpace HandleContext::s_coordinateSpace;
	bool HandleContext::s_snapEnabled;
	float HandleContext::s_translationSnap;
	Degrees HandleContext::s_rotationSnap;
	float HandleContext::s_scaleSnap;



    // Public Methods:
    // Init/Clear:
    void HandleContext::Init()
    {
        if (s_isInitialized)
            return;
        s_isInitialized = true;
        
        // Sizing:
        s_globalHandleScale = 1.5f;
		s_screenSizeInPixels = 100.0f;
        // Viewport:
		s_camera = {};
		s_viewportSize = Float2::zero;
		s_viewportMousePos = Float2::zero;
		s_viewportMousePos01 = Float2::zero;
		s_viewPortIsHovered = false;
        // Settings:
		s_coordinateSpace = CoordinateSpace::world;
		s_snapEnabled = false;
		s_translationSnap = 0.25f;
		s_rotationSnap = Degrees(15.0f);
		s_scaleSnap = 0.1f;
    }
    void HandleContext::Clear()
    {
        s_isInitialized = false;
		s_camera = {};
    }



    // Setters:
    void HandleContext::SetGlobalHandleScale(float scale)
    {
        s_globalHandleScale = scale;
    }
    void HandleContext::SetCamera(emberEcs::ComponentHandle<emberEcs::Camera> camera)
    {
        s_camera = camera;
    }
    void HandleContext::SetViewportSize(const Float2& viewportSize)
    {
        s_viewportSize = viewportSize;
    }
    void HandleContext::SetViewportMousePos(const Float2& viewportMousePos)
    {
        s_viewportMousePos = viewportMousePos;
    }
    void HandleContext::SetViewportMousePos01(const Float2& viewportMousePos01)
    {
        s_viewportMousePos01 = viewportMousePos01;
    }
    void HandleContext::SetViewPortIsHovered(bool viewPortIsHovered)
    {
        s_viewPortIsHovered = viewPortIsHovered;
    }
    void HandleContext::SetCoordinateSpace(CoordinateSpace coordinateSpace)
    {
        s_coordinateSpace = coordinateSpace;
    }
    void HandleContext::SetSnap(bool snapEnabled)
    {
        s_snapEnabled = snapEnabled;
    }
    void HandleContext::SetTranslationSnap(float translationSnap)
    {
        s_translationSnap = translationSnap;
    }
	void HandleContext::SetRotationSnap(Degrees rotationSnap)
    {
        s_rotationSnap = rotationSnap;
    }
    void HandleContext::SetScaleSnap(float scaleSnap)
    {
        s_scaleSnap = scaleSnap;
    }



    // Getters:
    float HandleContext::GetGlobalHandleScale()
    {
        return s_globalHandleScale;
    }
    emberEcs::Camera* HandleContext::GetCamera()
    {
        return s_camera.Get();
    }
    Float2 HandleContext::GetViewportSize()
    {
        return s_viewportSize;
    }
    Float2 HandleContext::GetViewportMousePos()
    {
        return s_viewportMousePos;
    }
    Float2 HandleContext::GetViewportMousePos01()
    {
        return s_viewportMousePos01;
    }
    bool HandleContext::GetViewPortIsHovered()
    {
        return s_viewPortIsHovered;
    }
    CoordinateSpace HandleContext::GetCoordinateSpace()
    {
        return s_coordinateSpace;
    }
    bool HandleContext::GetSnap()
    {
        return s_snapEnabled;
    }
    float HandleContext::GetTranslationSnap()
    {
        return s_translationSnap;
    }
	Degrees HandleContext::GetRotationSnap()
    {
        return s_rotationSnap;
    }
    float HandleContext::GetScaleSnap()
    {
        return s_scaleSnap;
    }



    // Helpers:
	float HandleContext::ComputeScreenSpaceScale(const Float3& worldPos)
	{
		emberEcs::Camera* pCamera = GetCamera();
		if (pCamera == nullptr)
			return 1.0f;

		float viewportHeight = s_viewportSize.y > 0.0f ? s_viewportSize.y : 1.0f;
		float viewportFraction = s_screenSizeInPixels / viewportHeight;
		if (pCamera->GetProjectionType() == emberEcs::Camera::ProjectionType::orthographic)
			return pCamera->GetOrthographicSize() * viewportFraction;

		Float3 cameraPos = pCamera->GetTransform().Get()->GetWorldPosition();
		float distance = (worldPos - cameraPos).Length();
		return 2.0f * distance * math::Tan(0.5f * pCamera->GetFov().ToRadians()) * viewportFraction;
	}
	float HandleContext::ApplyTranslationSnap(float translation)
	{
		if (!SnapIsActive())
			return translation;
		return SnapToIncrement(translation, s_translationSnap);
	}
	Degrees HandleContext::ApplyRotationSnap(Degrees angle)
	{
		if (!SnapIsActive())
			return angle;
		return Degrees(SnapToIncrement(angle.value, s_rotationSnap.value));
	}
	float HandleContext::ApplyScaleSnap(float scale)
	{
		if (!SnapIsActive())
			return scale;
		return SnapToIncrement(scale, s_scaleSnap);
	}



	// Private Methods:
	bool HandleContext::SnapIsActive()
	{
		// Left ctrl temporarily inverts the snap setting.
		bool invertSnap = emberCore::EventSystem::KeyDownOrHeld(emberCommon::Input::Key::CtrlLeft);
		return s_snapEnabled != invertSnap;
	}
	float HandleContext::SnapToIncrement(float value, float snapIncrement)
	{
		if (snapIncrement <= 0.0f)
			return value;
		return math::Round(value / snapIncrement) * snapIncrement;
	}
}