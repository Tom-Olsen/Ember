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
	bool directionalLightsActive = false;

	// Materials:
	DeferredMaterial pbrMaterial = MaterialManager::TryGetDeferredMaterial("pbrDeferredGeometryMaterial");
	DeferredMaterial lightSourceMaterial = pbrMaterial.CloneWithDefaultBindings("pointLightMaterial");
	lightSourceMaterial.SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial.SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
	DeferredMaterial roomMaterial = pbrMaterial.CloneWithDefaultBindings("roomMaterial");
	roomMaterial.SetTexture("colorMap", TextureManager::GetTexture("bricks1_color"));
	roomMaterial.SetTexture("roughnessMap", TextureManager::GetTexture("bricks1_roughness"));
	roomMaterial.SetTexture("normalMap", TextureManager::GetTexture("bricks1_normal"));
	roomMaterial.SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	roomMaterial.SetValue("SurfaceProperties", "surface_scaleOffset", Float4(1.0, 1.0, 0, 0));
	DeferredMaterial frameMaterial = pbrMaterial.CloneWithDefaultBindings("frameMaterial");
	frameMaterial.SetTexture("colorMap", TextureManager::GetTexture("metal0_color"));
	frameMaterial.SetTexture("normalMap", TextureManager::GetTexture("metal0_normal"));
	frameMaterial.SetTexture("metallicMap", TextureManager::GetTexture("metal0_metallic"));
	frameMaterial.SetTexture("roughnessMap", TextureManager::GetTexture("metal0_roughness"));
	frameMaterial.SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	frameMaterial.SetValue("SurfaceProperties", "surface_metallicity", 1.0f);
	frameMaterial.SetValue("SurfaceProperties", "surface_scaleOffset", Float4(0.25, 1, 0, 0));

	{// Camera:
		Entity& entity = *World::CreateEntity("mainCamera").Get();
		Float3 pos = Float3(9.0f, -9.0f, 9.0f);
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
	{// PointLight:
		Entity& entity = *World::CreateEntity("pointLight").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(MeshManager::GetMesh("cubeSphere"));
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
		Entity& entity = *World::CreateEntity("room").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetScale(10.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(MeshManager::GetMesh("unitCubeInverse"));
		pMeshRenderer->SetMaterial(roomMaterial);
	}
	{// Frame:
		Entity& entity = *World::CreateEntity("frame").Get();
		Float3 pos = Float3(0.0f, 0.0f, 0.0f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(MeshManager::GetMesh("frame"));
		pMeshRenderer->SetMaterial(frameMaterial);

		entity.AddComponent<SpinLocal>(Degrees(45.0f));
	}
}