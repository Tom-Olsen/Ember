#pragma once
#include "iHandleTarget.h"
#include "componentHandle.h"



// Forward declarations:
namespace emberEcs
{
	class Transform;
}



namespace emberEditor
{
	class TransformHandleTarget : public IHandleTarget
	{
	private: // Members:
		emberEcs::ComponentHandle<emberEcs::Transform> m_transform;

	public: // Methods:
		// Constructors:
		TransformHandleTarget();
		explicit TransformHandleTarget(emberEcs::ComponentHandle<emberEcs::Transform> transform);

		// Setters:
		void SetTransform(emberEcs::ComponentHandle<emberEcs::Transform> transform);

		// Capabilities:
		HandleCapabilities GetCapabilities() const override;

		// Translation:
		Float3 GetPosition() const override;
		void SetPosition(const Float3& position) override;

		// Rotation:
		Float3x3 GetRotation3x3() const override;
		void SetRotation(const Float3x3& rotation) override;

		// Scale:
		Float3 GetScale() const override;
		void SetScale(const Float3& scale) override;
	};
}