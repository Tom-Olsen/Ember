#include "rotateHandle.h"
#include "camera.h"
#include "commonCullMode.h"
#include "eventSystem.h"
#include "gizmo.h"
#include "handleContext.h"
#include "meshGenerator.h"
#include "transform.h"
#include "transformHandle.h"



namespace emberEditor
{
	// Static members:
    // Geometry:
	float RotateHandle::s_arcStart = 0.8f;
	float RotateHandle::s_arcEnd = 1.0f;
	float RotateHandle::s_arcWidth = s_arcEnd - s_arcStart;
	float RotateHandle::s_arcCornerCount = 32;
    // Interaction:
	Degrees RotateHandle::s_rotationSensitivity(0.5f);



	// Public methods:
	// Constructor/Destructor:
	RotateHandle::RotateHandle()
	{
		m_handleScale = 1.0f;
		m_coordinateSpace = CoordinateSpace::local;
		m_pHandleTarget = nullptr;
		m_isDragging = false;
		m_octantIndex = 0;
		ResetInteractionState();
		CreateMeshes();
	}
	RotateHandle::~RotateHandle()
	{

	}



	// Target:
	void RotateHandle::SetTarget(IHandleTarget* pHandleTarget)
	{
		if (m_pHandleTarget == pHandleTarget)
			return;
		ResetInteractionState();
		m_pHandleTarget = pHandleTarget;
	}
	void RotateHandle::ClearTarget()
	{
		m_pHandleTarget = nullptr;
		ResetInteractionState();
	}
	bool RotateHandle::HasTarget() const
	{
		return m_pHandleTarget != nullptr && m_pHandleTarget->CanRotate();
	}



	// Coordinate space:
	void RotateHandle::SetCoordinateSpace(CoordinateSpace coordinateSpace)
	{
		m_coordinateSpace = coordinateSpace;
	}
	CoordinateSpace RotateHandle::GetCoordinateSpace() const
	{
		return m_coordinateSpace;
	}



	// Handle:
	RotateHandle::SubHandle RotateHandle::GetHoveredSubHandle() const
	{
		return m_hoveredSubHandle;
	}
	RotateHandle::SubHandle RotateHandle::GetActiveSubHandle() const
	{
		return m_activeSubHandle;
	}
	bool RotateHandle::GetIsDragging() const
	{
		return m_isDragging;
	}



	// Update/Draw:
	void RotateHandle::Update()
	{
		if (!HasTarget() || HandleContext::GetCamera() == nullptr)
		{
			ResetInteractionState();
			return;
		}
		if (m_isDragging && !emberCore::EventSystem::MouseHeld(emberCommon::Input::MouseButton::Left))
		{
			if (emberCore::EventSystem::MouseUp(emberCommon::Input::MouseButton::Left))
				emberCore::EventSystem::ConsumeMouseButton(emberCommon::Input::MouseButton::Left);
			m_isDragging = false;
			ResetInteractionState();
		}
		UpdateOctant();
		UpdateHoveredSubHandle();
		TryBeginDrag();
		UpdateDrag();
	}
	void RotateHandle::Draw()
	{
		if (!HasTarget())
			return;
		Float4x4 localToWorldMatrix = LocalToWorldMatrix();

        // Draw central sphere:
		emberCore::Gizmo::SetIsOpaque(true);
		emberCore::Gizmo::SetIsLit(false);
		emberCore::Gizmo::SetCullMode(emberCommon::CullMode::back);
		emberCore::Gizmo::SetColor(TransformHandle::GetColorCenter());
        emberCore::Gizmo::DrawSphere(localToWorldMatrix * Float4x4::Scale(0.15f));

		// Draw arcs:
		emberCore::Gizmo::SetIsOpaque(true);
		emberCore::Gizmo::SetIsLit(false);
		emberCore::Gizmo::SetCullMode(emberCommon::CullMode::none);
		emberCore::Gizmo::SetColor(SubHandleStateColor(RotateHandle::SubHandle::axisX));
        emberCore::Gizmo::DrawMesh(m_arcMesh, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisX, m_octantIndex) * TransformHandle::GetRotationX());
		emberCore::Gizmo::SetColor(SubHandleStateColor(RotateHandle::SubHandle::axisY));
        emberCore::Gizmo::DrawMesh(m_arcMesh, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisY, m_octantIndex) * TransformHandle::GetRotationY());
		emberCore::Gizmo::SetColor(SubHandleStateColor(RotateHandle::SubHandle::axisZ));
        emberCore::Gizmo::DrawMesh(m_arcMesh, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisZ, m_octantIndex) * TransformHandle::GetRotationZ());

		// Restore default gizmo draw state:
		emberCore::Gizmo::SetDefaultState();
    }



	// Private methods:
	void RotateHandle::ResetInteractionState()
	{
		if (m_isDragging)
			emberCore::EventSystem::UnlockMouseButton(emberCommon::Input::MouseButton::Left);

		m_isDragging = false;
		m_hoveredSubHandle = RotateHandle::SubHandle::none;
		m_activeSubHandle = RotateHandle::SubHandle::none;
		m_dragStartRotation = Float3x3::identity;
		m_dragStartAngle = Degrees();
		m_dragStartMousePos = Float2::zero;
		m_dragAxisDir = Float3::zero;
	}



	// Mesh generation:
	void RotateHandle::CreateMeshes()
	{
		m_arcMesh = emberCore::MeshGenerator::ArcCurvedUv(s_arcStart, s_arcEnd, Degrees(90.0f), s_arcCornerCount);
	}





	void RotateHandle::TryBeginDrag()
	{
		// Return if no drag:
		if (m_isDragging || m_hoveredSubHandle == RotateHandle::SubHandle::none)
			return;
		if (!emberCore::EventSystem::MouseDown(emberCommon::Input::MouseButton::Left))
			return;

		// Begin drag:
		m_activeSubHandle = m_hoveredSubHandle;
		m_dragStartRotation = m_pHandleTarget->GetRotation3x3();
		m_dragStartMousePos = HandleContext::GetViewportMousePos();
		m_dragAxisDir = Float3(HandleRotationMatrix() * Float4(SubHandleDirection(m_activeSubHandle), 0.0f));
		if (m_dragAxisDir.IsEpsilonZero())
		{
			m_activeSubHandle = RotateHandle::SubHandle::none;
			return;
		}
		m_dragAxisDir = OctantRotationSign(m_octantIndex, m_activeSubHandle) * m_dragAxisDir.Normalize();
		m_dragStartAngle = RotationAngle(m_dragStartRotation, m_dragAxisDir, m_activeSubHandle);

		// Start drag:
		if (!emberCore::EventSystem::TryLockMouseButton(emberCommon::Input::MouseButton::Left))
		{
			m_activeSubHandle = RotateHandle::SubHandle::none;
			return;
		}
		m_isDragging = true;
		emberCore::EventSystem::ConsumeMouseButton(emberCommon::Input::MouseButton::Left);
    }
	void RotateHandle::UpdateDrag()
    {
		if (!m_isDragging)
			return;

		// Update entity rotation:
		Float2 mouseDelta = HandleContext::GetViewportMousePos() - m_dragStartMousePos;
		Degrees angle = s_rotationSensitivity * (mouseDelta.x - mouseDelta.y);
		angle = HandleContext::ApplyRotationSnap(m_dragStartAngle + angle) - m_dragStartAngle;
		m_pHandleTarget->SetRotation(Float3x3::Rotate(m_dragAxisDir, angle.ToRadians()) * m_dragStartRotation);
		emberCore::EventSystem::ConsumeMouseButton(emberCommon::Input::MouseButton::Left);
	}
	void RotateHandle::UpdateOctant()
	{
		if (m_isDragging)
			return;

		Float3 cameraDirection = HandleContext::GetCamera()->GetTransform()->GetWorldPosition() - m_pHandleTarget->GetPosition();
		if (cameraDirection.IsEpsilonZero())
			return;

		Float4x4 worldToHandleRotation = HandleRotationMatrix().Inverse();
		Float3 localCameraDirection = Float3(worldToHandleRotation * Float4(cameraDirection, 0.0f));
		if (localCameraDirection.IsEpsilonZero())
			return;

		m_octantIndex = 0;
		if (localCameraDirection.x < 0.0f)
			m_octantIndex |= 1;
		if (localCameraDirection.y < 0.0f)
			m_octantIndex |= 2;
		if (localCameraDirection.z < 0.0f)
			m_octantIndex |= 4;
    }
	void RotateHandle::UpdateHoveredSubHandle()
    {
		if (m_isDragging)
		{
			m_hoveredSubHandle = m_activeSubHandle;
			return;
		}

		m_hoveredSubHandle = RotateHandle::SubHandle::none;
		if (!HandleContext::GetViewPortIsHovered())
			return;

		// Raycast setup:
		Float4x4 localToWorldMatrix = LocalToWorldMatrix();
		Ray ray = HandleContext::GetCamera()->GetViewportRay(HandleContext::GetViewportMousePos01());
		float closestHitDistanceSq = math::maxValue;

		// Check each axis handle:
		TryPickAxisSubHandle(RotateHandle::SubHandle::axisX, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisX, m_octantIndex) * TransformHandle::GetRotationX(), ray, closestHitDistanceSq);
		TryPickAxisSubHandle(RotateHandle::SubHandle::axisY, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisY, m_octantIndex) * TransformHandle::GetRotationY(), ray, closestHitDistanceSq);
		TryPickAxisSubHandle(RotateHandle::SubHandle::axisZ, localToWorldMatrix * OctantMatrix(RotateHandle::SubHandle::axisZ, m_octantIndex) * TransformHandle::GetRotationZ(), ray, closestHitDistanceSq);
    }
		
    // Helpers:
	float RotateHandle::Size() const
    {
		if (!HasTarget())
			return 1.0f;
		return SizeAtPosition(m_pHandleTarget->GetPosition());
    }
	float RotateHandle::SizeAtPosition(const Float3& position) const
    {
		return m_handleScale * HandleContext::GetGlobalHandleScale() * HandleContext::ComputeScreenSpaceScale(position);
    }
	Float4x4 RotateHandle::HandleRotationMatrix() const
    {
		// Local space: align handle with the target's rotation.
		// World space: keep handle aligned with the world coordinate axis.
		if (m_coordinateSpace == CoordinateSpace::local && HasTarget())
			return m_pHandleTarget->GetRotation4x4();
		return Float4x4::identity;
    }
	Float4x4 RotateHandle::LocalToWorldMatrix()
    {
		if (!HasTarget())
			return Float4x4::identity;
		return Float4x4::TRS(m_pHandleTarget->GetPosition(), HandleRotationMatrix(), Size());
    }
	Float4 RotateHandle::SubHandleStateColor(RotateHandle::SubHandle subHandle)
    {
		if (m_activeSubHandle == subHandle)
			return TransformHandle::GetActiveColor();
		if (m_hoveredSubHandle == subHandle)
			return TransformHandle::GetHoverColor();
		return SubHandleBaseColor(subHandle);
    }
	void RotateHandle::TryPickAxisSubHandle(RotateHandle::SubHandle subHandle, const Float4x4& localToWorldMatrix, const Ray& ray, float& closestHitDistanceSq)
    {
		// Construct interaction quad matching the arc's visible quadrant:
		Float3 origin = Float3(localToWorldMatrix * Float4(0.0f, 0.0f, 0.0f, 1.0f));
		Float3 uCorner = Float3(localToWorldMatrix * Float4(s_arcEnd, 0.0f, 0.0f, 1.0f));
		Float3 vCorner = Float3(localToWorldMatrix * Float4(0.0f, s_arcEnd, 0.0f, 1.0f));
		Quad quad = Quad(origin, uCorner - origin, vCorner - origin);

		// Ray-quad hit:
		RayHit hit = quad.IntersectRay(ray);
		if (hit.GetHit())
		{
			// Radius restriction:
			float innerRadius = s_arcStart * Size();
			float outerRadius = s_arcEnd * Size();
			float radiusSq = Float3::DistanceSq(origin, hit.GetPoint());
			if (radiusSq < innerRadius * innerRadius || radiusSq > outerRadius * outerRadius)
				return;

			// Check if new hit is closer:
			float hitDistanceSq = Float3::DistanceSq(ray.origin, hit.GetPoint());
			if (hitDistanceSq < closestHitDistanceSq)
			{
				closestHitDistanceSq = hitDistanceSq;
				m_hoveredSubHandle = subHandle;
			}
		}
    }

    // Static helpers:
	Degrees RotateHandle::RotationAngle(const Float3x3& rotation, const Float3& axisDir, SubHandle subHandle)
	{
	    // Measure the signed rotation around axisDir.
		int axisIndex = static_cast<int>(subHandle) - static_cast<int>(SubHandle::axisX);
		int referenceIndex0 = (axisIndex + 1) % 3;
		int referenceIndex1 = (axisIndex + 2) % 3;

		// Select the two coordinate axes other than the rotation axis:
		Float3 referenceDirection0 = Float3x3::identity.GetColumn(referenceIndex0);
		Float3 referenceDirection1 = Float3x3::identity.GetColumn(referenceIndex1);
		Float3 rotatedDirection0 = rotation.GetColumn(referenceIndex0);
		Float3 rotatedDirection1 = rotation.GetColumn(referenceIndex1);

	    // Remove components parallel to the rotation axis:
		referenceDirection0 -= Float3::Dot(referenceDirection0, axisDir) * axisDir;
		referenceDirection1 -= Float3::Dot(referenceDirection1, axisDir) * axisDir;
		rotatedDirection0 -= Float3::Dot(rotatedDirection0, axisDir) * axisDir;
		rotatedDirection1 -= Float3::Dot(rotatedDirection1, axisDir) * axisDir;

		// Prefer the reference pair with the larger projected lengths:
		float projectionScore0 = referenceDirection0.LengthSq() * rotatedDirection0.LengthSq();
		float projectionScore1 = referenceDirection1.LengthSq() * rotatedDirection1.LengthSq();
		if (projectionScore1 > projectionScore0 + math::absEpsilon)
		{
			referenceDirection0 = referenceDirection1;
			rotatedDirection0 = rotatedDirection1;
		}

	    // Compute the signed angle between the projected directions around axisDir.
	    // The cross product determines the rotation sign; the dot product provides the cosine term.
		// Atan2 returns an angle in [-180°, +180°] after conversion.
		float signedCross = Float3::Dot(axisDir, Float3::Cross(referenceDirection0, rotatedDirection0));
		float dot = Float3::Dot(referenceDirection0, rotatedDirection0);
		return math::Atan2(signedCross, dot).ToDegrees();
	}
	Float3 RotateHandle::SubHandleDirection(RotateHandle::SubHandle subHandle)
    {
		switch (subHandle)
		{
			case RotateHandle::SubHandle::axisX: return Float3::right;
			case RotateHandle::SubHandle::axisY: return Float3::forward;
			case RotateHandle::SubHandle::axisZ: return Float3::up;
			default: return Float3::zero;
        }
    }
	Float4 RotateHandle::SubHandleBaseColor(RotateHandle::SubHandle subHandle)
    {
		switch (subHandle)
		{
			case RotateHandle::SubHandle::axisX: return TransformHandle::GetColorX();
			case RotateHandle::SubHandle::axisY: return TransformHandle::GetColorY();
			case RotateHandle::SubHandle::axisZ: return TransformHandle::GetColorZ();
			default: return Float4::zero;
		}
	}
	Float3 RotateHandle::OctantSigns(uint32_t octantIndex)
    {
		return Float3(
			(octantIndex & 1) == 0 ? 1.0f : -1.0f,
			(octantIndex & 2) == 0 ? 1.0f : -1.0f,
			(octantIndex & 4) == 0 ? 1.0f : -1.0f);
    }
	Float4x4 RotateHandle::OctantMatrix(RotateHandle::SubHandle subHandle, uint32_t octantIndex)
	{
		Float3 octantSigns = OctantSigns(octantIndex);
		float sign0 = 1.0f;
		float sign1 = 1.0f;
		switch (subHandle)
		{
			case RotateHandle::SubHandle::axisX:
				sign0 = octantSigns.y;
				sign1 = octantSigns.z;
				break;
			case RotateHandle::SubHandle::axisY:
				sign0 = octantSigns.z;
				sign1 = octantSigns.x;
				break;
			case RotateHandle::SubHandle::axisZ:
				sign0 = octantSigns.x;
				sign1 = octantSigns.y;
				break;
			default:
				return Float4x4::identity;
		}

		Float3 axis = SubHandleDirection(subHandle);
		if (sign0 < 0.0f && sign1 > 0.0f)
			return Float4x4::Rotate(axis, Radians(math::pi2));
		if (sign0 < 0.0f && sign1 < 0.0f)
			return Float4x4::Rotate(axis, Radians(math::pi));
		if (sign0 > 0.0f && sign1 < 0.0f)
			return Float4x4::Rotate(axis, Radians(-math::pi2));
		return Float4x4::identity;
	}
    float RotateHandle::OctantRotationSign(uint32_t octantIndex, RotateHandle::SubHandle subHandle)
    {
        // To have orientation be aligned with dragging direction x and y sub handles need some special rotation flips:
        if (subHandle == RotateHandle::SubHandle::axisX)
        {
            if (octantIndex == 0 || octantIndex == 2 || octantIndex == 5 || octantIndex == 7)
                return -1.0f;
        }
        else if (subHandle == RotateHandle::SubHandle::axisY)
        {
            if (octantIndex == 0 || octantIndex == 1 || octantIndex == 6 || octantIndex == 7)
                return -1.0f;
        }
        return 1.0f;
    }
}