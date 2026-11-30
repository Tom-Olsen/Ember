#pragma once
#include "component.h"
#include "commonLighting.h"
#include "emberMath.h"
#include <array>



// Forward declarations:
namespace emberCore
{
    class ShadowCascade;
}

namespace emberEcs
{
    // Forward declarations:
    class Camera;



	/// <summary>
	/// View direction is down = (0,0,-1).
	/// </summary>
	class DirectionalLight : public Component
	{
	private: // Members:
		float m_intensity;
		Float3 m_color;
		emberCommon::ShadowType m_shadowType;
		ComponentHandle<Camera> m_camera;	// optional camera override for shadow cascades.
		int m_shadowCascadeCount;
		float m_distributionFactor;				// €[0,1], 0 = linear, 1 = logarithmic
		mutable float m_shadowCascadeSplits[5];	// percentile splits for each shadow cascade € [0,1].
		std::array<emberCore::ShadowCascade*, 4> m_shadowCascades;
		mutable std::array<bool, 4> m_shadowCascadeMatricesValid;
		mutable bool m_shadowCascadeSplitsValid;
		bool m_drawFrustum;

	public: // Methods:
		// Constructor/Destructor:
		DirectionalLight();
		~DirectionalLight();

		// Setters:
		void SetIntensity(float intensity);
		void SetColor(const Float3& color);
		void SetShadowType(emberCommon::ShadowType shadowType);
		void SetCamera(ComponentHandle<Camera> camera);	// pass an empty handle to use the world camera for shadow cascades.
		void SetShadowCascadeCount(int shadowCascadeCount);
		void SetDistributionFactor(float distributionFactor);
		void SetDrawFrustum(bool drawFrustum);

		// Getters:
		float GetIntensity() const;
		Float3 GetColor() const;
		emberCommon::ShadowType GetShadowType() const;
		Camera* GetCamera() const;
		int GetShadowCascadeCount() const;
		float GetDistributionFactor() const;
		float GetShadowCascadeSplit(int index) const;
		Float4x4 GetViewMatrix(int shadowCascadeIndex);
		Float4x4 GetProjectionMatrix(int shadowCascadeIndex);

		// Overrides:
		void EarlyUpdate() override;
		void LateUpdate() override;

	private: // Methods:
		void InvalidateShadowCascades() const;
		void UpdateShadowCascadeSplits(const Camera& camera) const;
		void UpdateShadowCascade(int shadowCascadeIndex, const Float4x4& cameraLocalToWorldMatrix, const Float4x4& cameraProjectionMatrix, const Float3& direction) const;
	};
}