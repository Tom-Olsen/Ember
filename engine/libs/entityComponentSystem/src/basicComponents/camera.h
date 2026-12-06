#pragma once
#include "component.h"
#include "emberMath.h"



namespace emberEcs
{
	/// <summary>
	/// View direction is down = (0,0,-1).
	/// </summary>
	class Camera : public Component
	{
    public: // Enums:
	    enum class ProjectionType
        {
            perspective,
            orthographic
        };

	private: // Members:
		Degrees m_fov;
		float m_aspectRatio;
		float m_nearClip;
		float m_farClip;
		float m_orthographicSize;
		ProjectionType m_projectionType;
		Float4x4 m_projectionMatrix;
		bool m_updateProjectionMatrix;
		bool m_drawFrustum;

	public: // Methods:
		// Constructor/Destructor:
		Camera();
		~Camera();

		// Reflection callback:
		void RegisterReflection() override;

		// Setters:
		void SetFov(Degrees fov);
		void SetAspectRatio(float aspectRatio);
		void SetNearClip(float nearClip);
		void SetFarClip(float farClip);
		void SetOrthographicSize(float orthographicSize);
		void SetProjectionType(ProjectionType projectionType);
		void SetDrawFrustum(bool drawFrustum);

		// Getters:
		Degrees GetFov() const;
		float GetAspectRatio() const;
		float GetNearClip() const;
		float GetFarClip() const;
		float GetOrthographicSize() const;
		Float3 GetViewDirection() const;
		ProjectionType GetProjectionType() const;
		bool GetDrawFrustum() const;
		Float4x4 GetViewMatrix() const;
		Float4x4 GetProjectionMatrix();
		Ray GetViewportRay(const Float2& viewportPosition01);
		Ray GetClickRay();

		// Overrides:
		void LateUpdate() override;

	private: // Methods:
		void UpdateProjectionMatrix();
	};
}