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



inline void ShadowCascadeScene()
{
	SceneHandle scene = World::CreateScene("shadowCascadeScene");
	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	ForwardMaterial skyboxMaterial = AssetManager::GetMaterial<ForwardMaterial>("skybox");
	skyboxMaterial->SetTexture("colorMap", AssetManager::GetTexture("skybox0"));
	DeferredMaterial cubeArrayMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("floorMaterial"));
	cubeArrayMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks0_color"));
	cubeArrayMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks0_roughness"));
	cubeArrayMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks0_normal"));
	cubeArrayMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);

	{// Camera:
		Entity& entity = *scene->CreateEntity("mainCamera").Get();
		Float3 pos = Float3(0.0f, -40.0f, 20.0f);
		Float3x3 matrix = Float3x3::RotateThreeLeg(Float3::down, -pos, Float3::forward, Float3::up);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(200.0f);

		PostRenderEffects* pPostRenderEffects = entity.AddComponent<PostRenderEffects>().Get();
		CameraController* pCameraController = entity.AddComponent<CameraController>().Get();

		World::SetMainCamera(camera);
	}
	{// Skybox:
		Entity& entity = *scene->CreateEntity("skybox").Get();

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cube"));
		pMeshRenderer->SetMaterial(skyboxMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);
		pMeshRenderer->SetRaycastEnabled(false);
	}
	//{// ThreeLeg:
	//	Entity& entity = *scene->CreateEntity("threeLeg").Get();
	//	Float3 pos = Float3(-5.0f, 5.0f, 0.0f);
	//
	//	Transform* pTransform = entity.GetTransform().Get();
	//	pTransform->SetPosition(pos);
	//	pTransform->SetRotation(EulerDegrees(0.0f, 0.0f, 0.0f));
	//
	//	MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
	//	pMeshRenderer->SetMesh(AssetManager::GetMesh("threeLeg"));
	//	pMeshRenderer->SetMaterial(pbrMaterial));
	//	pMeshRenderer->SetCastShadows(true);
	//	pMeshRenderer->SetReceiveShadows(true);
	//}
	ComponentHandle<Camera> shadowCascadeCamera;
	{// TestCamera:
		Entity& entity = *scene->CreateEntity("testCamera").Get();
		Float3 pos = Float3(26.0f, 0.0f, 0.0f);
		Float3x3 matrix = Float3x3::rot90z * Float3x3::rot90x;

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		Camera* pCamera = camera.Get();
		pCamera->SetNearClip(0.5f);
		pCamera->SetFarClip(800.0f);
		pCamera->SetFov(Degrees(30.0f));
		pCamera->SetDrawFrustum(true);
		shadowCascadeCamera = camera;

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("camera"));
		pMeshRenderer->SetMaterial(pbrMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		entity.AddComponent<CameraController>()->SetIsActive(false);
	}
	{// Directional Light:
		Entity& entity = *scene->CreateEntity("directionalLight").Get();
		Float3 pos = Float3(0.0f, 3.0f, 0.0f);
		Float3 direction = Float3(-0.4f, 0.4f, -1.0f).Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		DirectionalLight* pDirectionalLight = entity.AddComponent<DirectionalLight>().Get();
		pDirectionalLight->SetIntensity(1.0f);
		pDirectionalLight->SetColor(Float3::white);
		pDirectionalLight->SetShadowType(emberCommon::ShadowType::soft);
		pDirectionalLight->SetCamera(shadowCascadeCamera);
		pDirectionalLight->SetShadowCascadeCount(4);
		pDirectionalLight->SetDistributionFactor(0.5f);
		pDirectionalLight->SetDrawFrustum(true);
	}
	{ // Floor:
		Entity& entity = *scene->CreateEntity("floor").Get();
		Float3 pos = Float3(0.0f, 0.0f, -0.5f);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetScale(100);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(pbrMaterial);
	}
	{// Cube Array:
		int N = 25;
		for (int i = 0; i < N; i++)
		{
			Entity& entity = *scene->CreateEntity("cube" + std::to_string(i)).Get();
			Float3 pos(-2 * i + 25, 0.0f, 0.0f);

			entity.GetTransform()->SetPosition(pos);

			MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
			pMeshRenderer->SetMesh(AssetManager::GetMesh("cube"));
			pMeshRenderer->SetMaterial(cubeArrayMaterial);
		}
	}
}