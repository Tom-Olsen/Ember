#include "renderer.h"
#include "assetManager.h"
#include "callProperties.h"
#include "commonMaterialPass.h"
#include "commonSubmesh.h"
#include "compute.h"
#include "emberTime.h"
#include "gizmoMaterial.h"
#include "gpuResourceFactory.h"
#include "iBuffer.h"
#include "iDescriptorSetBinding.h"
#include "iInstanceBuffer.h"
#include "iMaterial.h"
#include "iRenderer.h"
#include "instanceBuffer.h"
#include "logger.h"
#include "material.h"
#include "mesh.h"
#include "rendererTextureResource.h"
#include "shadowMaterial.h"
#include "texture2d.h"
#include "window.h"
#include <cassert>
#include <stdexcept>



namespace emberCore
{
	// Static members:
	bool Renderer::s_isInitialized = false;
	emberBackendInterface::IRenderer* Renderer::s_pIRenderer = nullptr;
	std::array<Float4x4, 6> Renderer::s_pointLightRotationMatrices;
	RendererTextureResource Renderer::s_finalRenderTexture(RendererTextureResource::Target::finalRender);
	RendererTextureResource Renderer::s_gizmoTexture(RendererTextureResource::Target::gizmo);
	emberBackendInterface::IRenderer* Renderer::GetInterfaceHandle()
	{
		return s_pIRenderer;
	}



	// Public Methods:
	// Initialization/Cleanup:
	void Renderer::Init(emberBackendInterface::IRenderer* pIRenderer)
	{
		if (s_isInitialized)
			return;
		if (pIRenderer == nullptr)
			throw std::runtime_error("Renderer::Init(...) failed. pIRenderer is nullptr.");

		s_pointLightRotationMatrices[0] = Float4x4::identity;
		s_pointLightRotationMatrices[1] = Float4x4::RotateY(Radians(math::pi2));
		s_pointLightRotationMatrices[2] = Float4x4::RotateY(Radians(math::pi));
		s_pointLightRotationMatrices[3] = Float4x4::RotateY(Radians(-math::pi2));
		s_pointLightRotationMatrices[4] = Float4x4::RotateX(Radians(math::pi2));
		s_pointLightRotationMatrices[5] = Float4x4::RotateX(Radians(-math::pi2));

		s_pIRenderer = pIRenderer;
		s_isInitialized = true;
	}
	void Renderer::Clear()
	{
		s_pIRenderer = nullptr;
		s_isInitialized = false;
	}



	// Main render loop:
	void Renderer::RenderFrame()
	{
		s_pIRenderer->RenderFrame(Time::GetTime(), Time::GetDeltaTime());
	}



	// Lightsources:
	void Renderer::SetAmbientLight(const Float3& color, float intensity)
	{
		s_pIRenderer->SetAmbientLight(color, intensity);
	}
	void Renderer::AddDirectionalLight(const Float3& direction, float intensity, const Float3& color, emberCommon::ShadowType shadowType, const Float4x4& worldToClipMatrix)
	{
		s_pIRenderer->AddDirectionalLight(direction, intensity, color, shadowType, worldToClipMatrix);
	}
	void Renderer::AddPositionalLight(const Float3& position, float intensity, const Float3& color, emberCommon::ShadowType shadowType, float blendStart, float blendEnd, const Float4x4& worldToClipMatrix)
	{
		s_pIRenderer->AddPositionalLight(position, intensity, color, shadowType, blendStart, blendEnd, worldToClipMatrix);
	}



	// Draw calls:
	void Renderer::DrawOutline(const Float4x4& localToWorldMatrix, Mesh mesh)
	{
		emberBackendInterface::IMesh* pIMesh = ResolveMesh(mesh);
		if (pIMesh == nullptr)
			return;

		CallProperties callProperties(s_pIRenderer->DrawOutline(pIMesh, 0));
		SetModelData(localToWorldMatrix, callProperties);
	}
	CallProperties Renderer::DrawMesh(const DrawData& drawData)
	{
		return DrawSubmesh(drawData, emberCommon::Submesh::entireMesh);
	}
	void Renderer::DrawMesh(const DrawData& drawData, CallProperties& callProperties)
	{
		DrawSubmesh(drawData, emberCommon::Submesh::entireMesh, callProperties);
	}
	CallProperties Renderer::DrawSubmesh(const DrawData& drawData, uint32_t submeshIndex)
	{
		emberBackendInterface::IMesh* pIMesh = ResolveMesh(drawData.mesh, submeshIndex);
		if (pIMesh == nullptr)
			return CallProperties::SkippedDraw();

		ValidateDrawData(drawData);
		emberBackendInterface::IMaterial* pIMaterial = ResolveSurfaceMaterial(drawData.material);
		emberCommon::CullMode cullMode = ResolveCullMode(drawData, pIMaterial);

		// Error material fallback:
		bool receiveShadows = drawData.receiveShadows;
		bool castShadows = drawData.castShadows;
		if (pIMaterial == AssetManager::GetErrorMaterial()->GetInterfaceHandle())
			receiveShadows = castShadows = false;

		// Valid draw call:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = s_pIRenderer->DrawMesh(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, receiveShadows, drawData.instanceCount, submeshIndex);
		CallProperties callProperties(pICallDescriptorSetBinding);
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		if (castShadows)
			callProperties.SetShadowProperties(DrawMeshShadow(drawData, pIMesh, submeshIndex));
		return callProperties;
	}
	void Renderer::DrawSubmesh(const DrawData& drawData, uint32_t submeshIndex, CallProperties& callProperties)
	{
		emberBackendInterface::IMesh* pIMesh = ResolveMesh(drawData.mesh, submeshIndex);
		if (pIMesh == nullptr)
			return;

		ValidateDrawData(drawData);
		emberBackendInterface::IMaterial* pIMaterial = ResolveSurfaceMaterial(drawData.material);
		emberCommon::CullMode cullMode = ResolveCullMode(drawData, pIMaterial);

		// Error material fallback:
		if (pIMaterial == AssetManager::GetErrorMaterial()->GetInterfaceHandle())
		{
			CallProperties fallbackCallProperties(s_pIRenderer->DrawMesh(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, false, drawData.instanceCount, submeshIndex));
			SetModelData(drawData.localToWorldMatrix, fallbackCallProperties);
			SetInstanceBuffer(drawData, fallbackCallProperties);
			return;
		}

		// Invalid callProperties fallback:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = callProperties.GetCallInterfaceHandle();
		if (pICallDescriptorSetBinding == nullptr)
		{
			LOG_WARN("Renderer::DrawMesh(...) received invalid CallProperties. Drawing with default call properties. Reassign CallProperties before reusing it for another draw call.");
			CallProperties fallbackCallProperties(s_pIRenderer->DrawMesh(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, drawData.receiveShadows, drawData.instanceCount, submeshIndex));
			SetModelData(drawData.localToWorldMatrix, fallbackCallProperties);
			SetInstanceBuffer(drawData, fallbackCallProperties);
			if (drawData.castShadows)
				fallbackCallProperties.SetShadowProperties(DrawMeshShadow(drawData, pIMesh, submeshIndex));
			return;
		}

		// Valid draw call:
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		s_pIRenderer->DrawMesh(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, pICallDescriptorSetBinding, cullMode, drawData.receiveShadows, drawData.instanceCount, submeshIndex);
		if (drawData.castShadows)
		{
			if (callProperties.HasShadowProperties())
				DrawMeshShadow(drawData, pIMesh, submeshIndex, callProperties.GetShadowProperties());
			else
				callProperties.SetShadowProperties(DrawMeshShadow(drawData, pIMesh, submeshIndex));
		}
	}
	CallProperties Renderer::DrawGizmo(const DrawData& drawData)
	{
		emberBackendInterface::IMesh* pIMesh = ResolveMesh(drawData.mesh);
		if (pIMesh == nullptr)
			return CallProperties::SkippedDraw();

		ValidateDrawData(drawData);
		emberBackendInterface::IMaterial* pIMaterial = ResolveGizmoMaterial(drawData.material);
		emberCommon::CullMode cullMode = ResolveCullMode(drawData, pIMaterial);

		// Valid draw call:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = s_pIRenderer->DrawGizmo(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, drawData.instanceCount);
		CallProperties callProperties(pICallDescriptorSetBinding);
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		return callProperties;
	}
	void Renderer::DrawGizmo(const DrawData& drawData, CallProperties& callProperties)
	{
		emberBackendInterface::IMesh* pIMesh = ResolveMesh(drawData.mesh);
		if (pIMesh == nullptr)
			return;

		ValidateDrawData(drawData);
		emberBackendInterface::IMaterial* pIMaterial = ResolveGizmoMaterial(drawData.material);
		emberCommon::CullMode cullMode = ResolveCullMode(drawData, pIMaterial);

		// Error gizmo material fallback:
		if (pIMaterial == AssetManager::GetErrorGizmoMaterial()->GetInterfaceHandle())
		{
			CallProperties fallbackCallProperties(s_pIRenderer->DrawGizmo(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, drawData.instanceCount));
			SetModelData(drawData.localToWorldMatrix, fallbackCallProperties);
			SetInstanceBuffer(drawData, fallbackCallProperties);
			return;
		}

		// Invalid callProperties fallback:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = callProperties.GetCallInterfaceHandle();
		if (pICallDescriptorSetBinding == nullptr)
		{
			LOG_WARN("Renderer::DrawGizmo(...) received invalid CallProperties. Drawing with default call properties. Reassign CallProperties before reusing it for another draw call.");
			CallProperties fallbackCallProperties(s_pIRenderer->DrawGizmo(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, cullMode, drawData.instanceCount));
			SetModelData(drawData.localToWorldMatrix, fallbackCallProperties);
			SetInstanceBuffer(drawData, fallbackCallProperties);
			return;
		}

		// Valid draw call:
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		s_pIRenderer->DrawGizmo(drawData.localToWorldMatrix.GetTranslation(), pIMesh, pIMaterial, pICallDescriptorSetBinding, cullMode, drawData.instanceCount);
	}



	// Getters:
	uint32_t Renderer::GetRenderWidth()
	{
		return s_pIRenderer->GetRenderWidth();
	}
	uint32_t Renderer::GetRenderHeight()
	{
		return s_pIRenderer->GetRenderHeight();
	}
	bool Renderer::TryGetDirectionalLight(emberCommon::DirectionalLight& directionalLight, uint32_t index)
	{
		return s_pIRenderer->TryGetDirectionalLight(directionalLight, index);
	}
	bool Renderer::TryGetPositionalLight(emberCommon::PositionalLight& positionalLight, uint32_t index)
	{
		return s_pIRenderer->TryGetPositionalLight(positionalLight, index);
	}
	const uint32_t Renderer::GetShadowMapResolution()
	{
		return s_pIRenderer->GetShadowMapResolution();
	}
	const Uint2 Renderer::GetSurfaceExtent()
	{
		return s_pIRenderer->GetSurfaceExtent();
	}
	const Float4x4& Renderer::GetPointLightRotationMatrix(int faceIndex)
	{
		return s_pointLightRotationMatrices[faceIndex];
	}
	Texture2d Renderer::GetFinalRenderTexture()
	{
		return s_finalRenderTexture;
	}
	Texture2d Renderer::GetGizmoTexture()
	{
		return s_gizmoTexture;
	}
	float Renderer::GetDepthBiasConstantFactor()
	{
		return s_pIRenderer->GetDepthBiasConstantFactor();
	}
	float Renderer::GetDepthBiasClamp()
	{
		return s_pIRenderer->GetDepthBiasClamp();
	}
	float Renderer::GetDepthBiasSlopeFactor()
	{
		return s_pIRenderer->GetDepthBiasSlopeFactor();
	}
	const Float4& Renderer::GetOutlineColor()
	{
		return s_pIRenderer->GetOutlineColor();
	}
	int Renderer::GetOutlineThickness()
	{
		return s_pIRenderer->GetOutlineThickness();
	}
	int Renderer::GetDeferredLightingRenderMode()
	{
		return s_pIRenderer->GetDeferredLightingRenderMode();
	}
	uint32_t Renderer::GetFrameIndex()
	{
		return s_pIRenderer ? s_pIRenderer->GetFrameIndex() : 0;
	}
	bool Renderer::IsFrameFinished(uint32_t frameIndex)
	{
		return s_pIRenderer ? s_pIRenderer->IsFrameFinished(frameIndex) : true;
	}



	// Setters:
	void Renderer::SetActiveCamera(const Float3& position, const Float4x4& viewMatrix, const Float4x4& projectionMatrix)
	{
		s_pIRenderer->SetActiveCamera(position, viewMatrix, projectionMatrix);
	}
	void Renderer::SetDepthBiasConstantFactor(float depthBiasConstantFactor)
	{
		s_pIRenderer->SetDepthBiasConstantFactor(depthBiasConstantFactor);
	}
	void Renderer::SetDepthBiasClamp(float depthBiasClamp)
	{
		s_pIRenderer->SetDepthBiasClamp(depthBiasClamp);
	}
	void Renderer::SetDepthBiasSlopeFactor(float depthBiasSlopeFactor)
	{
		s_pIRenderer->SetDepthBiasSlopeFactor(depthBiasSlopeFactor);
	}
	void Renderer::SetOutlineColor(const Float4& outlineColor)
	{
		s_pIRenderer->SetOutlineColor(outlineColor);
	}
	void Renderer::SetOutlineThickness(int outlineThickness)
	{
		s_pIRenderer->SetOutlineThickness(outlineThickness);
	}
	void Renderer::SetDeferredLightingRenderMode(int renderMode)
	{
		s_pIRenderer->SetDeferredLightingRenderMode(renderMode);
	}



	// Functionallity forwarding:
	void Renderer::CollectGarbage()
	{
		s_pIRenderer->CollectGarbage();
	}
	void Renderer::WaitDeviceIdle()
	{
		s_pIRenderer->WaitDeviceIdle();
	}
	void Renderer::WaitForFrameFinished(uint32_t frameIndex)
	{
        s_pIRenderer->WaitForFrameFinished(frameIndex);
	}



    // Debugging:
	void Renderer::DumpBufferAllocations()
    {
        s_pIRenderer->DumpBufferAllocations();
    }
	void Renderer::DumpImageAllocations()
    {
        s_pIRenderer->DumpImageAllocations();
    }



	// Private Methods:
	// Draw mesh helpers:
	void Renderer::ValidateDrawData(const DrawData& drawData)
	{
		if (drawData.instanceCount == 0 && drawData.instanceBuffer != InstanceBuffer())
			LOG_WARN("Renderer received an instance buffer with instanceCount 0. Ignoring the instance buffer for this non-instanced draw.");
		if (drawData.instanceCount > 0 && drawData.instanceBuffer.IsValid() && drawData.instanceCount > drawData.instanceBuffer->GetCount())
			LOG_WARN("Renderer received an instanceCount that exceeds the instance buffer element count.");
	}
	emberBackendInterface::IMesh* Renderer::ResolveMesh(Mesh mesh, uint32_t submeshIndex)
	{
		const MeshResource* pMesh = mesh.Get();
		if (pMesh == nullptr || pMesh->IsEmpty())
			return nullptr;
		if (submeshIndex != emberCommon::Submesh::entireMesh && pMesh->GetSubmesh(submeshIndex).triangleCount == 0)
			return nullptr;

		emberBackendInterface::IMesh* pIMesh = pMesh->GetInterfaceHandle();
		if (pIMesh == nullptr)
			LOG_WARN("Renderer::ResolveMesh(...) received a non-empty mesh without a backend mesh.");
		return pIMesh;
	}
	emberCommon::CullMode Renderer::ResolveCullMode(const DrawData& drawData, emberBackendInterface::IMaterial* pIMaterial)
	{
		assert(pIMaterial != nullptr);
		assert(drawData.cullMode != emberCommon::CullMode::count);
		emberCommon::CullMode cullMode = (drawData.cullMode == emberCommon::CullMode::materialDefault) ? pIMaterial->GetCullMode() : drawData.cullMode;
		assert(cullMode != emberCommon::CullMode::count);
		assert(cullMode != emberCommon::CullMode::materialDefault);
		return cullMode;
	}



	// Set default bindings:
	void Renderer::SetModelData(const Float4x4& localToWorldMatrix, CallProperties& callProperties)
	{
		if (!callProperties.HasBinding("ModelMatrizes"))
			return;

		// Get old model matrizes:
		Float4x4 localToWorldMatrixOld = callProperties.GetFloat4x4("ModelMatrizes", "model_localToWorldMatrix");
		Float4x4 worldToLocalMatrixOld = callProperties.GetFloat4x4("ModelMatrizes", "model_worldToLocalMatrix");
		if (localToWorldMatrixOld == Float4x4::zero)
		{
			localToWorldMatrixOld = localToWorldMatrix;
			worldToLocalMatrixOld = localToWorldMatrix.Inverse();
		}
		
		// Set old model matrizes:
		callProperties.SetValue("ModelMatrizes", "model_localToWorldMatrixOld", localToWorldMatrixOld);
		callProperties.SetValue("ModelMatrizes", "model_worldToLocalMatrixOld", worldToLocalMatrixOld);
		
		// Set new model matrizes:
		callProperties.SetValue("ModelMatrizes", "model_localToWorldMatrix", localToWorldMatrix);
		callProperties.SetValue("ModelMatrizes", "model_worldToLocalMatrix", localToWorldMatrix.Inverse());
	}
	void Renderer::SetInstanceBuffer(const DrawData& drawData, CallProperties& callProperties)
	{
		if (drawData.instanceCount == 0 || drawData.instanceBuffer == InstanceBuffer())
			return;
		if (!drawData.instanceBuffer.IsValid())
		{
			LOG_WARN("Renderer received an expired instance buffer. Drawing without the instance buffer.");
			return;
		}
		if (!callProperties.HasBinding("instanceBuffer"))
		{
			LOG_WARN("Renderer received an instance buffer, but the draw shader does not expose an instanceBuffer binding. Drawing without the instance buffer.");
			return;
		}
		callProperties.SetBuffer("instanceBuffer", drawData.instanceBuffer);
		emberBackendInterface::IInstanceBuffer& instanceBuffer = dynamic_cast<emberBackendInterface::IInstanceBuffer&>(*drawData.instanceBuffer->GetInterfaceHandle());
		if (callProperties.HasBinding("instanceBufferOld"))
			callProperties.SetBuffer("instanceBufferOld", instanceBuffer.GetBufferOld());
		instanceBuffer.DispatchCopyToOldBuffer(*Compute::PostRender::GetInterfaceHandle());
	}



	// Shadow draws calls:
	CallProperties Renderer::DrawMeshShadow(const DrawData& drawData, emberBackendInterface::IMesh* pIMesh, uint32_t submeshIndex)
	{
		emberBackendInterface::IMaterial* pIMaterial = ResolveShadowMaterial(drawData.material);
		if (pIMaterial == nullptr)
			return CallProperties::SkippedDraw();

		// Valid draw call:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = s_pIRenderer->DrawMeshShadow(pIMesh, pIMaterial, drawData.instanceCount, submeshIndex);
		CallProperties callProperties(pICallDescriptorSetBinding);
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		return callProperties;
	}
	void Renderer::DrawMeshShadow(const DrawData& drawData, emberBackendInterface::IMesh* pIMesh, uint32_t submeshIndex, CallProperties& callProperties)
	{
		emberBackendInterface::IMaterial* pIMaterial = ResolveShadowMaterial(drawData.material);
		if (pIMaterial == nullptr)
			return;

		// Invalid callProperties fallback:
		emberBackendInterface::IDescriptorSetBinding* pICallDescriptorSetBinding = callProperties.GetCallInterfaceHandle();
		if (pICallDescriptorSetBinding == nullptr)
		{
			LOG_WARN("Renderer::DrawMesh(...) received invalid shadow CallProperties. Drawing the shadow with default call properties.");
			CallProperties fallbackCallProperties = DrawMeshShadow(drawData, pIMesh, submeshIndex);
			return;
		}

		// Valid draw call:
		SetModelData(drawData.localToWorldMatrix, callProperties);
		SetInstanceBuffer(drawData, callProperties);
		s_pIRenderer->DrawMeshShadow(pIMesh, pIMaterial, pICallDescriptorSetBinding, drawData.instanceCount, submeshIndex);
	}



	// Material resolution:
	emberBackendInterface::IMaterial* Renderer::ResolveSurfaceMaterial(Material material)
	{
		// Resolve invalid and non-surface materials to the error material:
		const MaterialResource* pMaterial = material.Get();
		if (pMaterial != nullptr && pMaterial->IsValid() && emberCommon::IsSurfaceMaterialPass(pMaterial->GetMaterialPass()))
			return pMaterial->GetInterfaceHandle();
		return AssetManager::GetErrorMaterial()->GetInterfaceHandle();
	}
	emberBackendInterface::IMaterial* Renderer::ResolveGizmoMaterial(Material material)
	{
		// Resolve invalid and non-gizmo materials to the error gizmo material:
		const MaterialResource* pMaterial = material.Get();
		if (pMaterial != nullptr && pMaterial->IsValid() && pMaterial->GetMaterialPass() == emberCommon::MaterialPass::gizmo)
			return pMaterial->GetInterfaceHandle();
		return AssetManager::GetErrorGizmoMaterial()->GetInterfaceHandle();
	}
	emberBackendInterface::IMaterial* Renderer::ResolveShadowMaterial(Material surfaceMaterial)
	{
		const MaterialResource* pSurfaceMaterial = surfaceMaterial.Get();
		if (pSurfaceMaterial == nullptr || !pSurfaceMaterial->IsValid())
			return nullptr;
		const MaterialResource* pShadowMaterial = pSurfaceMaterial->GetShadowMaterial().Get();
		return pShadowMaterial != nullptr ? pShadowMaterial->TryGetInterfaceHandle() : nullptr;
	}
}