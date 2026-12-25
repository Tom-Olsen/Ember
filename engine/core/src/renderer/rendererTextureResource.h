#pragma once
#include "texture2d.h"



namespace emberCore
{
	// Exposes a render target of the renderer backend as a texture.
	// The backend owns the target and can return a different one each frame, so it is resolved on every access.
	class RendererTextureResource : public Texture2dResource
	{
	public: // Enums:
		enum class Target
		{
			finalRender,
			gizmo
		};

	private: // Members:
		Target m_target;

	public: // Methods:
		// Constructor/Destructor:
		explicit RendererTextureResource(Target target);
		~RendererTextureResource();

	private: // Methods:
		// Backend access:
		emberBackendInterface::ITexture* TryGetInterfaceHandle() const override;
	};
}