#include "directionalLight.h"
#include "camera.h"
#include "gizmo.h"
#include "logger.h"
#include "material.h"
#include "materialManager.h"
#include "meshManager.h"
#include "reflection.h"
#include "renderer.h"
#include "transform.h"
#include "world.h"
#include <algorithm>
using namespace emberCommon;
using namespace emberCore;



namespace emberEcs
{
	// Public Methods:
	// Constructor/Destructor:
	DirectionalLight::DirectionalLight()
	{
		m_intensity = 1.0f;
		m_color = Float3::white;
		m_shadowType = ShadowType::hard;
		m_shadowCascadeCount = s_maxShadowCascadeCount;
		m_distributionFactor = 0.0f;
		m_drawFrustum = false;
		InitializeShadowCascades();
	}
	DirectionalLight::DirectionalLight(const DirectionalLight& other)
		: Component(other)
		, m_intensity(other.m_intensity)
		, m_color(other.m_color)
		, m_shadowType(other.m_shadowType)
		, m_camera(other.m_camera)
		, m_shadowCascadeCount(other.m_shadowCascadeCount)
		, m_distributionFactor(other.m_distributionFactor)
		, m_drawFrustum(other.m_drawFrustum)
	{
		InitializeShadowCascades();
	}
	DirectionalLight::~DirectionalLight()
	{

	}



	// Reflection callback:
	void DirectionalLight::RegisterReflection()
	{
		if (Reflection::IsRegistered<DirectionalLight>())
			return;

		Component::RegisterReflection();
		Reflection::Register<DirectionalLight>()
			.Base<Component>()
			.Property<&DirectionalLight::GetIntensity, &DirectionalLight::SetIntensity>("intensity").Inspectable()
			.Property<&DirectionalLight::GetColor, &DirectionalLight::SetColor>("color").Inspectable()
			.Property<&DirectionalLight::GetShadowType, &DirectionalLight::SetShadowType>("shadowType").Inspectable()
			.Property<&DirectionalLight::GetCamera, &DirectionalLight::SetCamera>("camera").Inspectable().ReadOnly()
			.Property<&DirectionalLight::GetShadowCascadeCount, &DirectionalLight::SetShadowCascadeCount>("shadowCascadeCount").Inspectable()
			.Property<&DirectionalLight::GetDistributionFactor, &DirectionalLight::SetDistributionFactor>("distributionFactor").Inspectable().Range({0.0f, 1.0f});

		if (!Reflection::IsRegistered<emberCommon::ShadowType>())
		{
			Reflection::Register<emberCommon::ShadowType>()
				.EnumValue<emberCommon::ShadowType::hard>("Hard")
				.EnumValue<emberCommon::ShadowType::soft>("Soft");
		}
	}



	// Setters:
	void DirectionalLight::SetIntensity(float intensity)
	{
		m_intensity = std::max(intensity, 0.0f);
	}
	void DirectionalLight::SetColor(const Float3& color)
	{
		m_color = color;
	}
	void DirectionalLight::SetShadowType(ShadowType shadowType)
	{
		m_shadowType = shadowType;
	}
	void DirectionalLight::SetCamera(ComponentHandle<Camera> camera)
	{
		m_camera = camera;
		InvalidateShadowCascades();
	}
	void DirectionalLight::SetShadowCascadeCount(int shadowCascadeCount)
	{
		if (shadowCascadeCount < 0)
		{
			LOG_WARN("Directional Light Shadow Cascade Count '{}' invalid. Setting it to min value, 1.", shadowCascadeCount);
			shadowCascadeCount = 1;
		}
		if (shadowCascadeCount > s_maxShadowCascadeCount)
		{
			LOG_WARN("Directional Light Shadow Cascade Count '{}' invalid. Setting it to max value, {}.", shadowCascadeCount, s_maxShadowCascadeCount);
			shadowCascadeCount = s_maxShadowCascadeCount;
		}
		m_shadowCascadeCount = shadowCascadeCount;
		InvalidateShadowCascades();
	}
	void DirectionalLight::SetDistributionFactor(float distributionFactor)
	{
		m_distributionFactor = distributionFactor;
		InvalidateShadowCascades();
	}
	void DirectionalLight::SetDrawFrustum(bool drawFrustum)
	{
		m_drawFrustum = drawFrustum;
	}

	// Getters:
	float DirectionalLight::GetIntensity() const
	{
		return m_intensity;
	}
	Float3 DirectionalLight::GetColor() const
	{
		return m_color;
	}
	ShadowType DirectionalLight::GetShadowType() const
	{
		return m_shadowType;
	}
	ComponentHandle<Camera> DirectionalLight::GetCamera() const
	{
		return m_camera;
	}
	int DirectionalLight::GetShadowCascadeCount() const
	{
		return m_shadowCascadeCount;
	}
	float DirectionalLight::GetDistributionFactor() const
	{
		return m_distributionFactor;
	}
	float DirectionalLight::GetShadowCascadeSplit(int index) const
	{
		index = math::Clamp(index, 0, s_maxShadowCascadeCount);
		return m_shadowCascadeSplits[index];
	}
	Float4x4 DirectionalLight::GetViewMatrix(int shadowCascadeIndex)
	{
		Camera* pCamera = GetCameraComponent();
		if (pCamera == nullptr)
			return Float4x4::identity;
		UpdateShadowCascades(*pCamera, shadowCascadeIndex, shadowCascadeIndex + 1);
		return m_shadowCascades[shadowCascadeIndex].GetViewMatrix();
	}
	Float4x4 DirectionalLight::GetProjectionMatrix(int shadowCascadeIndex)
	{
		Camera* pCamera = GetCameraComponent();
		if (pCamera == nullptr)
			return Float4x4::identity;
		UpdateShadowCascades(*pCamera, shadowCascadeIndex, shadowCascadeIndex + 1);
		return m_shadowCascades[shadowCascadeIndex].GetProjectionMatrix();
	}



	// Overrides:
	void DirectionalLight::EarlyUpdate()
	{
		InvalidateShadowCascades();
	}
	void DirectionalLight::LateUpdate()
	{
		Camera* pCamera = GetCameraComponent();
		if (pCamera == nullptr)
			return;

		// Update shadow cascades and add directional lights to renderer:
		UpdateShadowCascades(*pCamera, 0, m_shadowCascadeCount);
		Float3 direction = GetTransform()->GetDown();
		for (int i = 0; i < m_shadowCascadeCount; i++)
		{
			Float4x4 worldToClipMatrix = m_shadowCascades[i].GetProjectionMatrix() * m_shadowCascades[i].GetViewMatrix();
			Renderer::AddDirectionalLight(direction, m_intensity, m_color, m_shadowType, worldToClipMatrix);
		}

		// Visualization for debugging:
		if (m_drawFrustum)
		{
			Mesh& fourLeg = MeshManager::GetMesh("fourLeg");
			Float4 colors[s_maxShadowCascadeCount] = { Float4::red, Float4::green, Float4::blue, Float4::yellow };
			for (int i = 0; i < (int)m_shadowCascadeCount; i++)
			{
				Float4x4 localToWorldMatrix = m_shadowCascades[i].GetViewMatrix().Inverse();
            	Gizmo::SetIsOpaque(true);
            	Gizmo::SetIsLit(false);
            	Gizmo::SetCullMode(emberCommon::CullMode::back);
            	Gizmo::SetColor(Float4::white);
				Gizmo::DrawMesh(fourLeg, localToWorldMatrix);
				Gizmo::SetColor(colors[i]);
				Gizmo::DrawFrustum(localToWorldMatrix, m_shadowCascades[i].GetProjectionMatrix());
			}
		}
	}



	// Private Methods:
	Camera* DirectionalLight::GetCameraComponent() const
	{
		Camera* pCamera = GetCamera().Get();
		return pCamera != nullptr ? pCamera : World::GetActiveCamera().Get();
	}
	void DirectionalLight::InitializeShadowCascades()
	{
		for (int i = 0; i <= s_maxShadowCascadeCount; i++)
			m_shadowCascadeSplits[i] = static_cast<float>(i) / s_maxShadowCascadeCount;
		InvalidateShadowCascades();
	}
	void DirectionalLight::InvalidateShadowCascades() const
	{
		m_shadowCascadeSplitsValid = false;
		for (int i = 0; i < s_maxShadowCascadeCount; i++)
			m_shadowCascadeMatricesValid[i] = false;
	}
	void DirectionalLight::UpdateShadowCascadeSplits(const Camera& camera) const
	{
		if (m_shadowCascadeSplitsValid)
			return;

		float n = camera.GetNearClip();
		float f = camera.GetFarClip();
		for (int i = 0; i < m_shadowCascadeCount + 1; i++)
		{
			float linear = (float)i / (float)m_shadowCascadeCount;
			float logarithmic = (n * math::Pow(((f + n) / n), ((float)i / (float)m_shadowCascadeCount)) - n) / f;
			m_shadowCascadeSplits[i] = (1.0f - m_distributionFactor) * linear + m_distributionFactor * logarithmic;
		}
		m_shadowCascadeSplitsValid = true;
	}
	void DirectionalLight::UpdateShadowCascades(Camera& camera, int firstCascade, int endCascade)
	{
		const auto end = m_shadowCascadeMatricesValid.cbegin() + endCascade;
		if (std::find(m_shadowCascadeMatricesValid.cbegin() + firstCascade, end, false) == end)
			return;

		UpdateShadowCascadeSplits(camera);
		const Bounds sceneBounds = World::GetActiveBounds();
		const Float4x4 cameraLocalToWorldMatrix = camera.GetTransform()->GetLocalToWorldMatrix();
		const Float4x4 cameraProjectionMatrix = camera.GetProjectionMatrix();
		const Float3 direction = GetTransform()->GetDown();
		for (int i = firstCascade; i < endCascade; i++)
		{
			if (m_shadowCascadeMatricesValid[i])
				continue;
			m_shadowCascades[i].Update(cameraLocalToWorldMatrix, cameraProjectionMatrix, direction, m_shadowCascadeSplits[i], m_shadowCascadeSplits[i + 1], sceneBounds);
			m_shadowCascadeMatricesValid[i] = true;
		}
	}
}