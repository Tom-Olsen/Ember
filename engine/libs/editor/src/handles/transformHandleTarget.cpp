#include "transformHandleTarget.h"
#include "transform.h"



namespace emberEditor
{
	// Public Methods:
	// Constructors:
	TransformHandleTarget::TransformHandleTarget()
	{

	}
	TransformHandleTarget::TransformHandleTarget(emberEcs::ComponentHandle<emberEcs::Transform> transform)
	{
		m_transform = transform;
	}



	// Setters:
	void TransformHandleTarget::SetTransform(emberEcs::ComponentHandle<emberEcs::Transform> transform)
	{
		m_transform = transform;
	}



	// Capabilities:
	IHandleTarget::HandleCapabilities TransformHandleTarget::GetCapabilities() const
	{
		if (!m_transform.IsValid())
			return IHandleTarget::HandleCapabilities::none;
		return IHandleTarget::HandleCapabilities::translateRotateScale;
	}



	// Translation:
	Float3 TransformHandleTarget::GetPosition() const
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return Float3::zero;
		return pTransform->GetWorldPosition();
	}
	void TransformHandleTarget::SetPosition(const Float3& position)
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return;
		pTransform->SetWorldPosition(position);
	}



	// Rotation:
	Float3x3 TransformHandleTarget::GetRotation3x3() const
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return Float3x3::identity;
		return pTransform->GetWorldRotation3x3();
	}
	void TransformHandleTarget::SetRotation(const Float3x3& rotation)
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return;
		pTransform->SetWorldRotation(rotation);
	}



	// Scale:
	Float3 TransformHandleTarget::GetScale() const
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return Float3::one;
		return pTransform->GetScale();
	}
	void TransformHandleTarget::SetScale(const Float3& scale)
	{
		emberEcs::Transform* pTransform = m_transform.Get();
		if (pTransform == nullptr)
			return;
		pTransform->SetScale(scale);
	}
}