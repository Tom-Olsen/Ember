#pragma once
#include "emberEngine.h"
// Custom components:
#include "drawMeshData.h"
#include "meshTester.h"
#include "spinGlobal.h"
#include "spinLocal.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberEngine;



inline void SingleQuadScene()
{
	// Materials:
	DeferredMaterial pbrMaterial = MaterialManager::TryGetDeferredMaterial("pbrDeferredGeometryMaterial");
	DeferredMaterial lightSourceMaterial = pbrMaterial.CloneWithDefaultBindings("pointLightMaterial");
	lightSourceMaterial.SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial.SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
	DeferredMaterial quatMaterial = pbrMaterial.CloneWithDefaultBindings("quatMaterial");
	quatMaterial.SetTexture("colorMap", TextureManager::GetTexture("example"));
	//quatMaterial.SetTexture("roughnessMap", TextureManager::GetTexture("wood1_roughness"));
	//quatMaterial.SetTexture("normalMap", TextureManager::GetTexture("wood1_normal"));
	//quatMaterial.SetValue("SurfaceProperties", "surface_roughness", 1.0f);

	{// Camera:
		Entity& entity = *World::CreateEntity("mainCamera").Get();
		Float3 pos = Float3(0.0f, -2.0f, 1.5f);
		Float3x3 matrix = Float3x3::RotateThreeLeg(Float3::down, -pos, Float3::forward, Float3::up);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotationMatrix(matrix);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		Camera* pCamera = camera.Get();
		pCamera->SetFarClip(1000.0f);

		PostRenderEffects* pPostRenderEffects = entity.AddComponent<PostRenderEffects>().Get();
		CameraController* cameraController = entity.AddComponent<CameraController>().Get();

		World::SetActiveCamera(camera);
	}
	{// SpotLight:
		Entity& entity = *World::CreateEntity("light2").Get();
		Float3 pos = Float3(0.0f, 0.0f, 5.0f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(MeshManager::GetMesh("fourLeg"));
		pMeshRenderer->SetMaterial(lightSourceMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		//SpinGlobal* pSpinGlobal = entity.AddComponent<SpinGlobal>(Float3::zero, EulerDegrees(0.0f, 90.0f, 0.0f)).Get();

		SpotLight* pSpotLight = entity.AddComponent<SpotLight>().Get();
		pSpotLight->SetColor(Float3::white);
		pSpotLight->SetIntensity(200.0f);
		pSpotLight->SetNearClip(1.1f);
		pSpotLight->SetFarClip(20.0f);
		pSpotLight->SetFov(Degrees(30.0f));
		pSpotLight->SetBlendStart(0.7f);
		pSpotLight->SetBlendEnd(0.9f);
		pSpotLight->SetDrawFrustum(false);
		pSpotLight->SetShadowType(emberCommon::ShadowType::soft);
	}
	{// Quad:
		Entity& entity = *World::CreateEntity("quad").Get();

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(0.0f, 0.0f, 0.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(MeshManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(quatMaterial);
		pMeshRenderer->GetCallProperties().SetValue("SurfaceProperties", "surface_scaleOffset", Float4(1, 1, 0, 0));

		SpinLocal* pSpinLocal = entity.AddComponent<SpinLocal>(Degrees(45.0f)).Get();

		//DrawMeshData* pDrawMeshData = entity.AddComponent<DrawMeshData>().Get();
	}
}