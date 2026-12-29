#include "rendererTextureResource.h"
#include "iRenderer.h"
#include "renderer.h"



namespace emberCore
{
	// Public Methods:
	// Constructor/Destructor:
	RendererTextureResource::RendererTextureResource(Target target)
		: Texture2dResource("", nullptr, emberCommon::TextureUsage::renderTarget), m_target(target)
	{

	}
	RendererTextureResource::~RendererTextureResource() = default;



	// Private Methods:
	// Backend access:
	emberBackendInterface::ITexture* RendererTextureResource::TryGetInterfaceHandle() const
	{
		emberBackendInterface::IRenderer* pIRenderer = Renderer::GetInterfaceHandle();
		if (pIRenderer == nullptr)
			return nullptr;
		return m_target == Target::finalRender ? pIRenderer->GetFinalRenderTexture() : pIRenderer->GetGizmoTexture();
	}
}