#include "transform.h"
#include "entity.h"
#include "reflection.h"



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	Transform::Transform()
		: Transform(Float3::zero)
	{

	}
	Transform::Transform(const Float3& position, const Float3x3& rotationMatrix, const Float3& scale)
		: m_position(position), m_rotationMatrix(rotationMatrix), m_scale(scale), m_skew(Float3::zero)
	{

	}
	Transform::Transform(const Transform& other)
		: Component(other)
		, m_position(other.m_position)
		, m_rotationMatrix(other.m_rotationMatrix)
		, m_scale(other.m_scale)
		, m_skew(other.m_skew)
	{

	}
	Transform::~Transform()
	{

	}



	// Reflection callback:
	void Transform::RegisterReflection()
	{
		if (Reflection::IsRegistered<Transform>())
			return;

		Component::RegisterReflection();
		Reflection::Register<Transform>()
			.Base<Component>()
			.Property<&Transform::GetPosition, static_cast<void (Transform::*)(const Float3&)>(&Transform::SetPosition)>("position")
				.Serializable().Inspectable()
			.Property<&Transform::GetRotation, static_cast<void (Transform::*)(const EulerDegrees&)>(&Transform::SetRotation)>("rotation")
				.Serializable().Inspectable()
			.Property<&Transform::GetScale, static_cast<void (Transform::*)(const Float3&)>(&Transform::SetScale)>("scale")
				.Serializable().Inspectable()
			.Property<&Transform::GetSkew, static_cast<void (Transform::*)(const Float3&)>(&Transform::SetSkew)>("skew")
				.Serializable();
	}



	// Setters:
	void Transform::SetPosition(float x, float y, float z)
	{
		SetPosition(Float3(x, y, z));
	}
	void Transform::SetPosition(const Float3& position)
	{
		if (m_position == position)
			return;
		m_position = position;
		MarkMatricesDirty();
	}
	void Transform::SetRotation(const Float3x3& rotationMatrix)
	{
		if (m_rotationMatrix == rotationMatrix)
			return;
		m_rotationMatrix = rotationMatrix;
		MarkMatricesDirty();
	}
	void Transform::SetRotation(Degrees x, Degrees y, Degrees z)
	{
		SetRotation(EulerDegrees(x, y, z));
	}
	void Transform::SetRotation(Radians x, Radians y, Radians z)
	{
		SetRotation(EulerRadians(x, y, z));
	}
	void Transform::SetRotation(const EulerDegrees& angles)
	{
		SetRotation(angles.ToRadians());
	}
	void Transform::SetRotation(const EulerRadians& angles)
	{
		SetRotation(Float3x3::Rotate(angles));
	}
	void Transform::SetScale(float scale)
	{
		SetScale(Float3(scale));
	}
	void Transform::SetScale(float x, float y, float z)
	{
		SetScale(Float3(x, y, z));
	}
	void Transform::SetScale(const Float3& scale)
	{
		if (m_scale == scale)
			return;
		m_scale = scale;
		MarkMatricesDirty();
	}
	void Transform::SetSkew(float x, float y, float z)
	{
		SetSkew(Float3(x, y, z));
	}
	void Transform::SetSkew(const Float3& skew)
	{
		if (m_skew == skew)
			return;
		m_skew = skew;
		MarkMatricesDirty();
	}
	void Transform::SetWorldPosition(const Float3& position)
	{
		Transform* pParent = GetParentTransform();
		if (pParent == nullptr)
			SetPosition(position);
		else
		{
			const Float4x4 parentWorldToLocal = pParent->GetWorldToLocalMatrix();
			if (parentWorldToLocal != Float4x4::zero)
				SetPosition(Float3(parentWorldToLocal * Float4(position, 1.0f)));
		}
	}
	void Transform::SetWorldRotation(const Float3x3& rotationMatrix)
	{
		Transform* pParent = GetParentTransform();
		if (pParent == nullptr)
			SetRotation(rotationMatrix);
		else
			SetRotation(pParent->GetWorldRotation3x3().Transpose() * rotationMatrix);
	}
	void Transform::SetWorldRotation(Degrees x, Degrees y, Degrees z)
	{
		SetWorldRotation(EulerDegrees(x, y, z));
	}
	void Transform::SetWorldRotation(Radians x, Radians y, Radians z)
	{
		SetWorldRotation(EulerRadians(x, y, z));
	}
	void Transform::SetWorldRotation(const EulerDegrees& angles)
	{
		SetWorldRotation(angles.ToRadians());
	}
	void Transform::SetWorldRotation(const EulerRadians& angles)
	{
		SetWorldRotation(Float3x3::Rotate(angles));
	}
	void Transform::SetLocalToWorldMatrix(const Float4x4& localToWorldMatrix)
	{
		if (!localToWorldMatrix.IsAffine())
			return;

		Transform* pParent = GetParentTransform();
		if (pParent == nullptr)
			SetLocalToParentMatrix(localToWorldMatrix);
		else
		{
			const Float4x4 parentWorldToLocal = pParent->GetWorldToLocalMatrix();
			if (parentWorldToLocal != Float4x4::zero)
				SetLocalToParentMatrix(parentWorldToLocal * localToWorldMatrix);
		}
	}



	// Getters:
	bool Transform::CanDisable() const
	{
		return false;
	}
	Float3 Transform::GetPosition() const
	{
		return m_position;
	}
	Float4x4 Transform::GetPosition4x4() const
    {
        return Float4x4::Translate(m_position);
    }
	EulerDegrees Transform::GetRotation() const
	{
		return EulerDegrees(m_rotationMatrix);
	}
	Float3x3 Transform::GetRotation3x3() const
	{
		return m_rotationMatrix;
	}
	Float4x4 Transform::GetRotation4x4() const
	{
		return Float4x4(m_rotationMatrix);
	}
	Float3 Transform::GetScale() const
	{
		return m_scale;
	}
    Float3x3 Transform::GetScale3x3() const
    {
        return Float3x3::Scale(m_scale);
    }
    Float4x4 Transform::GetScale4x4() const
    {
        return Float4x4::Scale(m_scale);
    }
	Float3 Transform::GetSkew() const
	{
		return m_skew;
	}
	Float3 Transform::GetWorldPosition()
	{
		return GetLocalToWorldMatrix().GetTranslation();
	}
	Float3x3 Transform::GetWorldRotation3x3()
	{
		Float3x3 worldRotation = m_rotationMatrix;
		for (const Transform* pAncestor = GetParentTransform(); pAncestor != nullptr; pAncestor = pAncestor->GetParentTransform())
			worldRotation = pAncestor->m_rotationMatrix * worldRotation;
		return worldRotation;
	}
	Float3 Transform::GetWorldScale()
	{
		Transform* pParent = GetParentTransform();
		if (pParent == nullptr)
			return m_scale;

		Float3x3 rotation;
		Float3x3 parentStretch;
		(Float3x3(pParent->GetLocalToWorldMatrix()) * m_rotationMatrix).DecomposeQR(rotation, parentStretch);

		// The diagonal of the triangular stretch product gives the world scale.
		const Float3 scale = Float3(parentStretch[{0, 0}], parentStretch[{1, 1}], parentStretch[{2, 2}]) * m_scale;
		const float zSign = (scale.x < 0.0f) != (scale.y < 0.0f) ? -1.0f : 1.0f;
		return Float3(math::Abs(scale.x), math::Abs(scale.y), scale.z * zSign);
	}
	Float4x4 Transform::GetLocalToWorldMatrix()
	{
		UpdateWorldMatrices();
		return m_localToWorldMatrix;
	}
	Float4x4 Transform::GetWorldToLocalMatrix()
	{
		UpdateWorldMatrices();
		return m_worldToLocalMatrix;
	}
	Float4x4 Transform::GetLocalToWorldNormalMatrix()
	{
		UpdateWorldMatrices();
		return m_localToWorldNormalMatrix;
	}
	Float4x4 Transform::GetWorldToLocalNormalMatrix()
	{
		UpdateWorldMatrices();
		return m_worldToLocalNormalMatrix;
	}
	Float3 Transform::GetRight()
	{
		return Float3(GetLocalToWorldMatrix().GetColumn(0));
	}
	Float3 Transform::GetLeft()
	{
		return -GetRight();
	}
	Float3 Transform::GetForward()
	{
		return Float3(GetLocalToWorldMatrix().GetColumn(1));
	}
	Float3 Transform::GetBack()
	{
		return -GetForward();
	}
	Float3 Transform::GetUp()
	{
		return Float3(GetLocalToWorldMatrix().GetColumn(2));
	}
	Float3 Transform::GetDown()
	{
		return -GetUp();
	}



	// Private Methods:
	// Local transform:
	void Transform::SetLocalToParentMatrix(const Float4x4& localToParent)
	{
		m_position = localToParent.GetTranslation();
		Float3x3 rotation;
		Float3x3 stretch;
		localToParent.DecomposeLinear(rotation, stretch);
		m_rotationMatrix = rotation;
		m_scale = Float3(stretch[{0, 0}], stretch[{1, 1}], stretch[{2, 2}]);
		m_skew = Float3(stretch[{1, 2}], stretch[{0, 2}], stretch[{0, 1}]);
		MarkMatricesDirty();
	}
	Float4x4 Transform::GetLocalToParentMatrix() const
	{
		const Float3 offDiagonal(m_skew.z, m_skew.y, m_skew.x);
		const Float3x3 stretch = Float3x3::UpperTriangular(m_scale, offDiagonal);
		return Float4x4::TR(m_position, m_rotationMatrix * stretch);
	}



	// World transform:
	Transform* Transform::GetParentTransform() const
	{
		return m_pEntity != nullptr && m_pEntity->m_pParent != nullptr ? &m_pEntity->m_pParent->m_transform : nullptr;
	}
	void Transform::MarkMatricesDirty()
	{
		if (m_matricesDirty)
			return;
		m_matricesDirty = true;
		if (m_pEntity != nullptr)
		{
			for (Entity* pChild : m_pEntity->m_children)
				pChild->m_transform.MarkMatricesDirty();
		}
	}
	void Transform::UpdateWorldMatrices()
	{
		// Entities queued for destruction keep their parent pointer but are removed from its child list.
		// Recompute their world matrices because parent changes no longer mark them dirty.
		if (!m_matricesDirty && (m_pEntity == nullptr || !m_pEntity->m_isDestructionQueued))
			return;

		m_localToWorldMatrix = GetLocalToParentMatrix();
		const bool hasZeroScale = m_scale.x == 0.0f || m_scale.y == 0.0f || m_scale.z == 0.0f;
		m_worldToLocalMatrix = hasZeroScale ? Float4x4::zero : m_localToWorldMatrix.Inverse();
		if (Transform* pParent = GetParentTransform())
		{
			pParent->UpdateWorldMatrices();
			m_localToWorldMatrix = pParent->m_localToWorldMatrix * m_localToWorldMatrix;
			m_worldToLocalMatrix = m_worldToLocalMatrix * pParent->m_worldToLocalMatrix;
		}
		m_localToWorldNormalMatrix = m_worldToLocalMatrix.Transpose();
		m_worldToLocalNormalMatrix = m_localToWorldMatrix.Transpose();
		m_matricesDirty = false;
	}
}