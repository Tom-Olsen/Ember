#include "ssr.h"
#include "callProperties.h"
#include "compute.h"
#include "computeShaderManager.h"
#include "renderer.h"
#include <algorithm>
#include <utility>



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	Ssr::Ssr()
	{
		m_ssrComputeShader = ComputeShaderManager::TryGetComputeShader("ssr");
		m_ssrReflectionMapComputeShader = ComputeShaderManager::TryGetComputeShader("ssrMap");
		m_ssrCompositComputeShader = ComputeShaderManager::TryGetComputeShader("ssrComposit");
		m_ssrReflectionUvMapComputeShader = ComputeShaderManager::TryGetComputeShader("ssrUvMap");
		m_ssrUvCompositComputeShader = ComputeShaderManager::TryGetComputeShader("ssrUvComposit");
	}
	Ssr::~Ssr() = default;



	// Dispatch:
	void Ssr::Dispatch()
	{
		if (m_ssrMode == SsrMode::off || !HasEnvironmentMap())
			return;

		const uint32_t renderWidth = Renderer::GetRenderWidth();
		const uint32_t renderHeight = Renderer::GetRenderHeight();
		if (m_ssrMode == SsrMode::fullResolution)
		{
			CallProperties callProperties = Compute::PostLighting::DispatchComputeShader(m_ssrComputeShader, Uint3(renderWidth, renderHeight, 1));
			callProperties.SetTexture("environmentMap", m_environmentMap);
			return;
		}

		UpdateReflectionTextures(renderWidth, renderHeight);
		if (m_ssrMode == SsrMode::reflectionMap)
		{
			// sceneColorA (read) -> reflectionTexture
			{
				CallProperties callProperties = Compute::PostLighting::DispatchComputeShader(m_ssrReflectionMapComputeShader, Uint3(m_reflectionWidth, m_reflectionHeight, 1));
				callProperties.SetTexture("environmentMap", m_environmentMap);
				callProperties.SetTexture("reflectionMap", m_ssrReflectionTexture.GetTexture());
			}
			// finish write before read barrier
			Compute::PostLighting::DispatchBarrierWaitStorageWriteBeforeRead();
			// reflectionTexture -> sceneColorA (write)
			{
				CallProperties callProperties = Compute::PostLighting::DispatchComputeShader(m_ssrCompositComputeShader, Uint3(renderWidth, renderHeight, 1));
				callProperties.SetTexture("reflectionMap", m_ssrReflectionTexture.GetTexture());
			}
		}
		else if (m_ssrMode == SsrMode::reflectionUVMap)
		{
			// sceneColorA metadata -> reflectionUvTexture
			{
				CallProperties callProperties = Compute::PostLighting::DispatchComputeShader(m_ssrReflectionUvMapComputeShader, Uint3(m_reflectionWidth, m_reflectionHeight, 1));
				callProperties.SetTexture("reflectionUvMap", m_ssrReflectionUvTexture.GetTexture());
			}
			// finish write before read barrier
			Compute::PostLighting::DispatchBarrierWaitStorageWriteBeforeRead();
			// reflectionUvTexture + sceneColorA (read) -> sceneColorB (write)
			{
				CallProperties callProperties = Compute::PostLighting::DispatchComputeShader(m_ssrUvCompositComputeShader, Uint3(renderWidth, renderHeight, 1));
				callProperties.SetTexture("environmentMap", m_environmentMap);
				callProperties.SetTexture("reflectionUvMap", m_ssrReflectionUvTexture.GetTexture());
			}
		}
	}



	// Setters:
	void Ssr::SetEnvironmentMap(const TextureCube& environmentMap)
	{
		m_environmentMap = environmentMap;
	}
	void Ssr::SetSsrMode(SsrMode ssrMode)
	{
		m_ssrMode = ssrMode;
	}



	// Getters:
	bool Ssr::HasEnvironmentMap() const
	{
		return m_environmentMap.IsValid();
	}
	Ssr::SsrMode Ssr::GetSsrMode() const
	{
		return m_ssrMode;
	}



	// Private Methods:
	// Textures:
	void Ssr::UpdateReflectionTextures(uint32_t renderWidth, uint32_t renderHeight)
	{
		const uint32_t reflectionWidth = std::max(1u, renderWidth / 2);
		const uint32_t reflectionHeight = std::max(1u, renderHeight / 2);
		if (reflectionWidth == m_reflectionWidth && reflectionHeight == m_reflectionHeight)
			return;

		Texture2DOwner reflectionTexture("ssrReflectionTexture", reflectionWidth, reflectionHeight, emberCommon::TextureFormats::rgba16_sfloat, emberCommon::TextureUsage::storage, emberCommon::TextureImageCountMode::perFrameInFlight);
		Texture2DOwner reflectionUvTexture("ssrReflectionUvTexture", reflectionWidth, reflectionHeight, emberCommon::TextureFormats::rgba16_unorm, emberCommon::TextureUsage::storage, emberCommon::TextureImageCountMode::perFrameInFlight);
		m_ssrReflectionTexture = std::move(reflectionTexture);
		m_ssrReflectionUvTexture = std::move(reflectionUvTexture);
		m_reflectionWidth = reflectionWidth;
		m_reflectionHeight = reflectionHeight;
	}
}