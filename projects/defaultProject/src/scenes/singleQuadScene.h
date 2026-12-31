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
	SceneHandle scene = World::CreateScene("singleQuadScene");
	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	DeferredMaterial lightSourceMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("pointLightMaterial"));
	lightSourceMaterial->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
	DeferredMaterial quatMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("quatMaterial"));
	quatMaterial->SetTexture("colorMap", AssetManager::GetTexture("example"));
	quatMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(1, 1, 0, 0));
	//quatMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("wood1_roughness"));
	//quatMaterial->SetTexture("normalMap", AssetManager::GetTexture("wood1_normal"));
	//quatMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);

	{// Camera:
		Entity& entity = *scene->CreateEntity("mainCamera").Get();
		Float3 pos = Float3(0.0f, -2.0f, 1.5f);
		Float3x3 matrix = Float3x3::RotateThreeLeg(Float3::down, -pos, Float3::forward, Float3::up);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(1000.0f);

		PostRenderEffects* pPostRenderEffects = entity.AddComponent<PostRenderEffects>().Get();
		CameraController* pCameraController = entity.AddComponent<CameraController>().Get();

		World::SetMainCamera(camera);
	}
	{// SpotLight:
		Entity& entity = *scene->CreateEntity("light2").Get();
		Float3 pos = Float3(0.0f, 0.0f, 5.0f);

		entity.GetTransform()->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("fourLeg"));
		pMeshRenderer->SetMaterial(lightSourceMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		//SpinGlobal* pSpinGlobal = entity.AddComponent<SpinGlobal>().Get();
		//pSpinGlobal->SetSpeed(EulerDegrees(0.0f, 90.0f, 0.0f));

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
		Entity& entity = *scene->CreateEntity("quad").Get();

		entity.GetTransform()->SetPosition(0.0f, 0.0f, 0.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(quatMaterial);

		SpinLocal* pSpinLocal = entity.AddComponent<SpinLocal>().Get();

		//DrawMeshData* pDrawMeshData = entity.AddComponent<DrawMeshData>().Get();
	}
}