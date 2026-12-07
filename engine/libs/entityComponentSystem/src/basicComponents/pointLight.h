#pragma once
#include "component.h"
#include "commonLighting.h"
#include "emberMath.h"



namespace emberEcs
{
	class PointLight : public Component
	{
	public: // Members:

	private: // Members:
		float m_intensity;
		Float3 m_color;
		emberCommon::ShadowType m_shadowType;
		float m_nearClip;
		float m_farClip;
		bool m_updateProjectionMatrix;
		Float4x4 m_projectionMatrix;
		bool m_drawFrustum;

	public: // Methods:
		// Constructor/Destructor:
		PointLight();
		~PointLight();

		// Reflection callback:
		void RegisterReflection() override;

		// Setters:
		void SetIntensity(const float& intensity);
		void SetColor(const Float3& color = Float3::one);
		void SetShadowType(emberCommon::ShadowType shadowType);
		void SetNearClip(const float& nearClip);
		void SetFarClip(const float& farClip);
		void SetDrawFrustum(bool drawFrustum);

		// Getters:
		float GetIntensity() const;
		Float3 GetColor() const;
		emberCommon::ShadowType GetShadowType() const;
		float GetNearClip() const;
		float GetFarClip() const;
		Float4x4 GetViewMatrix() const;
		Float4x4 GetProjectionMatrix();

		// Overrides:
		void LateUpdate() override;

	private: // Methods:
		void UpdateProjectionMatrix();
	};
}