#pragma once
#include "emberEngine.h"
// Components:
#include "drawMeshData.h"
#include "meshTester.h"
#include "spinGlobal.h"
#include "spinLocal.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberEngine;



inline void PointLightScene()
{
	SceneHandle scene = World::CreateScene("pointLightScene");
	bool directionalLightsActive = false;

	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	DeferredMaterial lightSourceMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("pointLightMaterial"));
	lightSourceMaterial->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
	DeferredMaterial roomMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("roomMaterial"));
	roomMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks1_color"));
	roomMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks1_roughness"));
	roomMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks1_normal"));
	roomMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	roomMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(1.0, 1.0, 0, 0));
	DeferredMaterial frameMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("frameMaterial"));
	frameMaterial->SetTexture("colorMap", AssetManager::GetTexture("metal0_color"));
	frameMaterial->SetTexture("normalMap", AssetManager::GetTexture("metal0_normal"));
	frameMaterial->SetTexture("metallicMap", AssetManager::GetTexture("metal0_metallic"));
	frameMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("metal0_roughness"));
	frameMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	frameMaterial->SetValue("SurfaceProperties", "surface_metallicity", 1.0f);
	frameMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(0.25, 1, 0, 0));

	{// Camera:
		Entity& entity = *scene->CreateEntity("mainCamera").Get();
		Float3 pos = Float3(9.0f, -9.0f, 9.0f);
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
	{// PointLight:
		Entity& entity = *scene->CreateEntity("pointLight").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		entity.GetTransform()->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cubeSphere"));
		pMeshRenderer->SetMaterial(lightSourceMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		PointLight* pPointLight = entity.AddComponent<PointLight>().Get();
		pPointLight->SetIntensity(10.0f);
		pPointLight->SetColor(Float3(1.0f, 1.0f, 1.0f));
		pPointLight->SetNearClip(0.1f);
		pPointLight->SetFarClip(8.0f);
		pPointLight->SetShadowType(emberCommon::ShadowType::hard);
		//pPointLight->SetDrawFrustum(true);
	}
	{// Room:
		Entity& entity = *scene->CreateEntity("room").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetScale(10.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("unitCubeInverse"));
		pMeshRenderer->SetMaterial(roomMaterial);
	}
	{// Frame:
		Entity& entity = *scene->CreateEntity("frame").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		entity.GetTransform()->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("frame"));
		pMeshRenderer->SetMaterial(frameMaterial);

		entity.AddComponent<SpinLocal>();
	}
}