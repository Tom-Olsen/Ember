#pragma once
#include "component.h"
#include "commonLighting.h"
#include "emberMath.h"



namespace emberEcs
{
	/// <summary>
	/// View direction is down = (0,0,-1).
	/// </summary>
	class SpotLight : public Component
	{
	private: // Members:
		float m_intensity;
		Float3 m_color;
		emberCommon::ShadowType m_shadowType;
		Degrees m_fov;
		float m_nearClip;
		float m_farClip;
		float m_blendStart;
		float m_blendEnd;
		Float4x4 m_projectionMatrix;
		bool m_updateProjectionMatrix;
		bool m_drawFrustum;

	public: // Methods:
		// Constructor/Destructor:
		SpotLight();
		~SpotLight();

		// Reflection callback:
		void RegisterReflection() override;

		// Setters:
		void SetIntensity(const float& intensity);
		void SetColor(const Float3& color);
		void SetShadowType(emberCommon::ShadowType shadowType);
		void SetFov(Degrees fov);
		void SetNearClip(const float& nearClip);
		void SetFarClip(const float& farClip);
		void SetBlendStart(const float& blendStart);
		void SetBlendEnd(const float& blendEnd);
		void SetDrawFrustum(bool drawFrustum);

		// Getters:
		float GetIntensity() const;
		Float3 GetColor() const;
		emberCommon::ShadowType GetShadowType() const;
		Degrees GetFov() const;
		float GetNearClip() const;
		float GetFarClip() const;
		float GetBlendStart() const;
		float GetBlendEnd() const;
		Float4x4 GetViewMatrix() const;
		Float4x4 GetProjectionMatrix();

		// Overrides:
		void LateUpdate() override;

	private: // Methods:
		void UpdateProjectionMatrix();
	};
}