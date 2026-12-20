#include "cameraController.h"
#include "camera.h"
#include "commonInput.h"
#include "component.inl"
#include "emberTime.h"
#include "entity.inl"
#include "eventSystem.h"
#include "reflection.h"
#include "transform.h"
#include <cstdint>
using namespace emberCore;
using namespace emberCommon;



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	CameraController::CameraController()
	{
		m_isActive = true;
		m_isNavigating = false;
		m_moveSpeed = 6.5f;
		m_fastMoveMultiplier = 2.0f;
		m_rotationSpeed = Degrees(90.0f);
		m_zoomSpeed = 1.0f;
	}
	CameraController::~CameraController()
	{

	}



	// Reflection callback:
	void CameraController::RegisterReflection()
	{
		if (Reflection::IsRegistered<CameraController>())
			return;
			
		Component::RegisterReflection();
		Reflection::Register<CameraController>()
			.Base<Component>()
			.Property<&CameraController::m_isActive>("isActive").Serializable()
			.Property<&CameraController::m_moveSpeed>("moveSpeed").Serializable()
			.Property<&CameraController::m_fastMoveMultiplier>("fastMoveMultiplier").Serializable()
			.Property<&CameraController::m_rotationSpeed>("rotationSpeed").Serializable()
			.Property<&CameraController::m_zoomSpeed>("zoomSpeed").Serializable();
	}



	// Setter:
	void CameraController::SetIsActive(bool isActive)
	{
		m_isActive = isActive;
	}



	// Overrides:
	void CameraController::Update()
	{
		// Toggle isActive:
		if (EventSystem::KeyDown(Input::Key::Tab))
		{
			EventSystem::ConsumeKey(Input::Key::Tab);
			m_isActive = !m_isActive;
		}

		if (!m_isActive)
		{
			if (m_isNavigating)
				CancelNavigation();
			return;
		}

		UpdateNavigationLock();
		Translation();
		Rotation();
		Zoom();
		ControllerControls();
		TogglePerspectiveType();
	}



	// Private Methods:
	void CameraController::Translation()
	{
		if (!m_isNavigating)
			return;

		bool fastMovement = EventSystem::KeyDownOrHeld(Input::Key::ShiftLeft);
		if (fastMovement)
			EventSystem::ConsumeKey(Input::Key::ShiftLeft);
		float currentSpeed = fastMovement ? m_moveSpeed * m_fastMoveMultiplier : m_moveSpeed;

		Float3 direction = Float3::zero;
		Transform* pTransform = GetTransform().Get();
		if (EventSystem::KeyDownOrHeld(Input::Key::W))
		{
			direction -= pTransform->GetUp();
			EventSystem::ConsumeKey(Input::Key::W);
		}
		if (EventSystem::KeyDownOrHeld(Input::Key::S))
		{
			direction += pTransform->GetUp();
			EventSystem::ConsumeKey(Input::Key::S);
		}
		if (EventSystem::KeyDownOrHeld(Input::Key::A))
		{
			direction -= pTransform->GetRight();
			EventSystem::ConsumeKey(Input::Key::A);
		}
		if (EventSystem::KeyDownOrHeld(Input::Key::D))
		{
			direction += pTransform->GetRight();
			EventSystem::ConsumeKey(Input::Key::D);
		}
		if (EventSystem::KeyDownOrHeld(Input::Key::Q))
		{
			direction -= pTransform->GetForward();
			EventSystem::ConsumeKey(Input::Key::Q);
		}
		if (EventSystem::KeyDownOrHeld(Input::Key::E))
		{
			direction += pTransform->GetForward();
			EventSystem::ConsumeKey(Input::Key::E);
		}

		pTransform->SetWorldPosition(pTransform->GetWorldPosition() + direction * currentSpeed * Time::GetDeltaTime());
	}
	void CameraController::Rotation()
	{
		if (!m_isNavigating)
			return;

		if (EventSystem::MouseDown(Input::MouseButton::Right) || EventSystem::MouseHeld(Input::MouseButton::Right))
		{
			EventSystem::ConsumeMouseButton(Input::MouseButton::Right);
			Float2 mousePos = EventSystem::MousePos();
			Float2 mouseDelta = mousePos - m_mousePosOnDown;
			Degrees deltaX = 0.001f * m_rotationSpeed * mouseDelta.x;
			Degrees deltaY = 0.001f * m_rotationSpeed * mouseDelta.y;

			// Rotate around global Z-axis and local X-axis (note matrix multiplication order):
			Float3x3 rotZ = Float3x3::RotateZ(-deltaX.ToRadians());
			Float3x3 rotX = Float3x3::RotateX(-deltaY.ToRadians());
			GetTransform()->SetWorldRotation(rotZ * m_rotationMatrixOnDown * rotX);
		}
	}
	void CameraController::Zoom()
	{
		float mouseScroll = EventSystem::MouseScrollY();
		if (mouseScroll != 0)
		{
			EventSystem::ConsumeMouseScroll();
			bool fastMovement = EventSystem::KeyDownOrHeld(Input::Key::ShiftLeft);
			if (fastMovement)
				EventSystem::ConsumeKey(Input::Key::ShiftLeft);
			float currentSpeed = fastMovement ? m_zoomSpeed * m_fastMoveMultiplier : m_zoomSpeed;
			Transform* pTransform = GetTransform().Get();
			pTransform->SetWorldPosition(pTransform->GetWorldPosition() + mouseScroll * currentSpeed * pTransform->GetDown());
		}
	}
	void CameraController::ControllerControls()
	{
		uint32_t controllerId = EventSystem::GetMainControllerId();
		if (controllerId == EventSystem::invalidControllerId)
			return;
		Transform* pTransform = GetTransform().Get();

		// Translation xy:
		Float2 leftStick = EventSystem::ControllerLeftStick(controllerId);
		Float3 direction = leftStick.x * pTransform->GetRight() + leftStick.y * pTransform->GetUp();
		if (leftStick.x != 0.0f)
			EventSystem::ConsumeControllerAxis(controllerId, Input::ControllerAxis::LeftX);
		if (leftStick.y != 0.0f)
			EventSystem::ConsumeControllerAxis(controllerId, Input::ControllerAxis::LeftY);

		// Translation z:
		if (EventSystem::ControllerButtonDownOrHeld(controllerId, Input::ControllerButton::LeftShoulder))
		{
			direction -= pTransform->GetForward();
			EventSystem::ConsumeControllerButton(controllerId, Input::ControllerButton::LeftShoulder);
		}
		if (EventSystem::ControllerButtonDownOrHeld(controllerId, Input::ControllerButton::RightShoulder))
		{
			direction += pTransform->GetForward();
			EventSystem::ConsumeControllerButton(controllerId, Input::ControllerButton::RightShoulder);
		}
		pTransform->SetWorldPosition(pTransform->GetWorldPosition() + direction * m_moveSpeed * Time::GetDeltaTime());

		// Rotation:
		Float2 rightStick = EventSystem::ControllerRightStick(controllerId);
		if (rightStick.x != 0.0f)
			EventSystem::ConsumeControllerAxis(controllerId, Input::ControllerAxis::RightX);
		if (rightStick.y != 0.0f)
			EventSystem::ConsumeControllerAxis(controllerId, Input::ControllerAxis::RightY);
		if (!rightStick.IsEpsilonZero())
		{
			Degrees deltaX = m_rotationSpeed * Time::GetDeltaTime() * rightStick.x;
			Degrees deltaY = m_rotationSpeed * Time::GetDeltaTime() * rightStick.y;
			Float3x3 rotZ = Float3x3::RotateZ(-deltaX.ToRadians());
			Float3x3 rotX = Float3x3::RotateX(-deltaY.ToRadians());
			pTransform->SetWorldRotation(rotZ * pTransform->GetWorldRotation3x3() * rotX);
		}
	}
	void CameraController::TogglePerspectiveType()
	{
		if (EventSystem::KeyDown(Input::Key::P))
		{
			Camera* pCamera = GetComponent<Camera>().Get();
			if (pCamera == nullptr)
				return;

			Camera::ProjectionType currentType = pCamera->GetProjectionType();
			if (currentType == Camera::ProjectionType::perspective)
				pCamera->SetProjectionType(Camera::ProjectionType::orthographic);
			else if (currentType == Camera::ProjectionType::orthographic)
				pCamera->SetProjectionType(Camera::ProjectionType::perspective);
			EventSystem::ConsumeKey(Input::Key::P);
		}
	}
	void CameraController::UpdateNavigationLock()
	{
		if (EventSystem::MouseDown(Input::MouseButton::Right))
		{
			m_isNavigating = EventSystem::TryLockMouseButton(Input::MouseButton::Right);
			if (m_isNavigating)
			{
				EventSystem::TryLockKeyboard();
				EventSystem::ConsumeMouseButton(Input::MouseButton::Right);
				m_mousePosOnDown = EventSystem::MousePos();
				m_rotationMatrixOnDown = GetTransform()->GetWorldRotation3x3();
			}
		}

		if (!m_isNavigating)
			return;

		if (EventSystem::MouseUp(Input::MouseButton::Right))
		{
			EventSystem::ConsumeMouseButton(Input::MouseButton::Right);
			EventSystem::UnlockKeyboard();
			m_isNavigating = false;
		}
		else if (!EventSystem::MouseDown(Input::MouseButton::Right) && !EventSystem::MouseHeld(Input::MouseButton::Right))
			CancelNavigation();
	}
	void CameraController::CancelNavigation()
	{
		EventSystem::UnlockKeyboard();
		EventSystem::UnlockMouseButton(Input::MouseButton::Right);
		m_isNavigating = false;
	}
}