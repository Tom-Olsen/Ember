#pragma once
#include "commonBufferUsage.h"
#include "commonLighting.h"
#include "commonRendererCreateInfo.h"
#include "commonSubmesh.h"
#include "commonTextureFormat.h"
#include "commonTextureImageCountMode.h"
#include "commonTextureUsage.h"
#include "drawData.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include "texture2d.h"
#include <array>
#include <filesystem>



// Forward declarations:
namespace emberBackendInterface
{
	class IBuffer;
	class IComputeShader;
	class IDescriptorSetBinding;
	class IMaterial;
	class IMesh;
	class IRenderer;
	class ITexture;
}



namespace emberCore
{
	// Forward declarations:
	class ComputeShaderManager;
	class CallProperties;
	class RendererTextureResource;




	class EMBER_CORE_API Renderer
	{
		// Friends:
		friend class ComputeShaderManager;
		friend class MaterialManager;
		friend class MeshResource;
		friend class CallProperties;
		friend class RendererTextureResource;

	private: // Members:
		static bool s_isInitialized;
		static emberBackendInterface::IRenderer* s_pIRenderer;
		static std::array<Float4x4, 6> s_pointLightRotationMatrices;
		static RendererTextureResource s_finalRenderTexture;
		static RendererTextureResource s_gizmoTexture;
		static emberBackendInterface::IRenderer* GetInterfaceHandle();

	public: // Methods:
		// Initialization/Clear:
		static void Init(emberBackendInterface::IRenderer* pIRenderer);
		static void Clear();

		// Main render loop:
		static void RenderFrame();

		// Lightsources:
		static void SetAmbientLight(const Float3& color, float intensity);
		static void AddDirectionalLight(const Float3& direction, float intensity, const Float3& color, emberCommon::ShadowType shadowType, const Float4x4& worldToClipMatrix);
		static void AddPositionalLight(const Float3& position, float intensity, const Float3& color, emberCommon::ShadowType shadowType, float blendStart, float blendEnd, const Float4x4& worldToClipMatrix);

		// Draw calls:
		static void DrawOutline(const Float4x4& localToWorldMatrix, Mesh mesh);
		static CallProperties DrawMesh(const DrawData& drawData);
		static void DrawMesh(const DrawData& drawData, CallProperties& callProperties);
		static CallProperties DrawSubmesh(const DrawData& drawData, uint32_t submeshIndex);
		static void DrawSubmesh(const DrawData& drawData, uint32_t submeshIndex, CallProperties& callProperties);
		static CallProperties DrawGizmo(const DrawData& drawData);
		static void DrawGizmo(const DrawData& drawData, CallProperties& callProperties);

		// Getters:
		static uint32_t GetRenderWidth();
		static uint32_t GetRenderHeight();
		static bool TryGetDirectionalLight(emberCommon::DirectionalLight& directionalLight, uint32_t index);
		static bool TryGetPositionalLight(emberCommon::PositionalLight& positionalLight, uint32_t index);
		static const uint32_t GetShadowMapResolution();
		static const Uint2 GetSurfaceExtent();
		static const Float4x4& GetPointLightRotationMatrix(int faceIndex);
		static Texture2d GetFinalRenderTexture();
		static Texture2d GetGizmoTexture();
		static float GetDepthBiasConstantFactor();
		static float GetDepthBiasClamp();
		static float GetDepthBiasSlopeFactor();
		static const Float4& GetOutlineColor();
		static int GetOutlineThickness();
		static int GetDeferredLightingRenderMode();
		static uint32_t GetFrameIndex();
		static bool IsFrameFinished(uint32_t frameIndex);

		// Setters:
		static void SetActiveCamera(const Float3& position, const Float4x4& viewMatrix, const Float4x4& projectionMatrix);
		static void SetDepthBiasConstantFactor(float depthBiasConstantFactor);
		static void SetDepthBiasClamp(float depthBiasClamp);
		static void SetDepthBiasSlopeFactor(float depthBiasSlopeFactor);
		static void SetOutlineColor(const Float4& outlineColor);
		static void SetOutlineThickness(int outlineThickness);
		static void SetDeferredLightingRenderMode(int renderMode);

		// Functionallity forwarding:
		static void CollectGarbage();
		static void WaitDeviceIdle();
		static void WaitForFrameFinished(uint32_t frameIndex);

		// Debugging:
		static void DumpBufferAllocations();
		static void DumpImageAllocations();

	private: // Methods:
		// Draw mesh helpers:
		static void ValidateDrawData(const DrawData& drawData);
		static emberBackendInterface::IMesh* ResolveMesh(Mesh mesh, uint32_t submeshIndex = emberCommon::Submesh::entireMesh);
		static emberCommon::CullMode ResolveCullMode(const DrawData& drawData, emberBackendInterface::IMaterial* pIMaterial);
		
		// Set default bindings:
		static void SetModelData(const Float4x4& localToWorldMatrix, CallProperties& callProperties);
		static void SetInstanceBuffer(const DrawData& drawData, CallProperties& callProperties);

		// Shadow draws calls:
		static CallProperties DrawMeshShadow(const DrawData& drawData, emberBackendInterface::IMesh* pIMesh, uint32_t submeshIndex);
		static void DrawMeshShadow(const DrawData& drawData, emberBackendInterface::IMesh* pIMesh, uint32_t submeshIndex, CallProperties& callProperties);

		// Material resolution:
		static emberBackendInterface::IMaterial* ResolveSurfaceMaterial(Material material);
		static emberBackendInterface::IMaterial* ResolveGizmoMaterial(Material material);
		static emberBackendInterface::IMaterial* ResolveShadowMaterial(Material surfaceMaterial);

		// Delete all constructors:
		Renderer() = delete;
		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer(Renderer&&) = delete;
		Renderer& operator=(Renderer&&) = delete;
		~Renderer() = delete;
	};
}