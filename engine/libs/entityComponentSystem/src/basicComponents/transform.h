#pragma once
#include "component.h"
#include "emberMath.h"



namespace emberEcs
{
	// Forward declarations:
	class Entity;



	/// <summary>
	/// Righthanded system:
	/// +X = (1,0,0) is right
	/// +Y = (0,1,0) is forward
	/// +Z = (0,0,1) is up
    /// Rotations: pitch = x, roll = y, yaw = z.
	/// Default rotation order is yaw->pitch->roll = RotY * RotX * RotZ = 102.
	/// </summary>
	class Transform : public Component
	{
		// Friends:
		friend class Entity;

	private: // Members:
		Float3 m_position;
		Float3x3 m_rotationMatrix;
		Float3 m_scale;
		Float3 m_skew;	// X, Y, Z correspond to the YZ, XZ, and XY planes.
		Float4x4 m_localToWorldMatrix;
		Float4x4 m_worldToLocalMatrix;
		Float4x4 m_localToWorldNormalMatrix;
		Float4x4 m_worldToLocalNormalMatrix;
		bool m_matricesDirty = true;

	public: // Methods:
		// Constructor/Destructor:
		Transform();
		Transform(const Float3& position, const Float3x3& rotationMatrix = Float3x3::identity, const Float3& scale = Float3::one);
		~Transform();

		// Setters:
		void SetPosition(float x, float y, float z);
		void SetPosition(const Float3& position);
		void SetRotation(const Float3x3& rotationMatrix);
		void SetRotation(Degrees x, Degrees y, Degrees z, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetRotation(Radians x, Radians y, Radians z, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetRotation(const EulerDegrees& angles, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetRotation(const EulerRadians& angles, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetScale(float scale);
		void SetScale(float x, float y, float z);
		void SetScale(const Float3& scale);
		void SetSkew(float x, float y, float z);
		void SetSkew(const Float3& skew);
		void SetWorldPosition(const Float3& position);
		void SetWorldRotation(const Float3x3& rotationMatrix);
		void SetWorldRotation(Degrees x, Degrees y, Degrees z, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetWorldRotation(Radians x, Radians y, Radians z, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetWorldRotation(const EulerDegrees& angles, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetWorldRotation(const EulerRadians& angles, Uint3 rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		void SetLocalToWorldMatrix(const Float4x4& localToWorldMatrix);

		// Getters:
		Float3 GetPosition() const;
		Float4x4 GetPosition4x4() const;
		EulerDegrees GetRotation() const;
		Float3x3 GetRotation3x3() const;
		Float4x4 GetRotation4x4() const;
		Float3 GetScale() const;
        Float3x3 GetScale3x3() const;
        Float4x4 GetScale4x4() const;
		Float3 GetSkew() const;
		Float3 GetWorldPosition();
		Float3x3 GetWorldRotation3x3();
		Float3 GetWorldScale();
		Float4x4 GetLocalToWorldMatrix();
		Float4x4 GetWorldToLocalMatrix();
		Float4x4 GetLocalToWorldNormalMatrix();
		Float4x4 GetWorldToLocalNormalMatrix();
		Float3 GetRight();
		Float3 GetLeft();
		Float3 GetForward();
		Float3 GetBack();
		Float3 GetUp();
		Float3 GetDown();

	private: // Methods:
		// Local transform:
		void SetLocalToParentMatrix(const Float4x4& localToParent);
		Float4x4 GetLocalToParentMatrix() const;

		// World transform:
		Transform* GetParentTransform() const;
		void MarkMatricesDirty();
		void UpdateWorldMatrices();
	};
}