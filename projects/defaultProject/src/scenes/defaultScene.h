#pragma once
#include "application.h"
#include "emberEngine.h"
#include "ssrEditorWindow.h"
// Components:
#include "drawMeshData.h"
#include "meshTester.h"
#include "spinGlobal.h"
#include "spinLocal.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberEngine;



inline void DefaultScene()
{
	SceneHandle scene = World::CreateScene("defaultScene");
	bool showLightFrustums = false;

	// Ambient light:
	emberCore::Renderer::SetAmbientLight(Float3(1.0f, 1.0f, 1.0f), 0.35f);

	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	DeferredMaterial lightSourceMaterial0 = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("lightSourceMaterial0"));
	lightSourceMaterial0->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial0->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::white);
	DeferredMaterial lightSourceMaterial1 = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("lightSourceMaterial1"));
	lightSourceMaterial1->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial1->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::red);
	DeferredMaterial lightSourceMaterial2 = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("lightSourceMaterial2"));
	lightSourceMaterial2->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial2->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::green);
	DeferredMaterial lightSourceMaterial3 = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("lightSourceMaterial3"));
	lightSourceMaterial3->SetValue("SurfaceProperties", "surface_isLit", false);
	lightSourceMaterial3->SetValue("SurfaceProperties", "surface_diffuseColor", Float4::blue);
	TextureCube skyboxTexture = AssetManager::GetTexture<TextureCube>("skybox0");
	Ssr& ssr = emberApplication::Application::GetSsrEditorWindow()->GetSsr();
	ssr.SetEnvironmentMap(skyboxTexture);
	ssr.SetSsrMode(Ssr::SsrMode::reflectionUVMap);
	ForwardMaterial skyboxMaterial = AssetManager::GetMaterial<ForwardMaterial>("skybox");
	skyboxMaterial->SetTexture("colorMap", skyboxTexture);
	DeferredMaterial floorMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("floorMaterial"));
	floorMaterial->SetTexture("colorMap", AssetManager::GetTexture("ground0_color"));
	floorMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("ground0_roughness"));
	floorMaterial->SetTexture("normalMap", AssetManager::GetTexture("ground0_normal"));
	floorMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(10, 10, 0, 0));
	floorMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	floorMaterial->SetValue("SurfaceProperties", "surface_metallicity", 0.0f);
	DeferredMaterial wallMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("wallMaterial"));
	wallMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks0_color"));
	wallMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks0_roughness"));
	wallMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks0_normal"));
	wallMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	wallMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(10, 2, 0, 0));
	DeferredMaterial monkeyMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("monkeyMaterial"));
	monkeyMaterial->SetTexture("colorMap", AssetManager::GetTexture("metal0_color"));
	monkeyMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("metal0_roughness"));
	monkeyMaterial->SetTexture("normalMap", AssetManager::GetTexture("metal0_normal"));
	monkeyMaterial->SetValue("SurfaceProperties", "surface_diffuseColor", Float4(1.0f, 0.25f, 0.25f, 1.0f));
	monkeyMaterial->SetValue("SurfaceProperties", "surface_roughness", 0.5f);
	monkeyMaterial->SetValue("SurfaceProperties", "surface_metallicity", 0.5f);
	monkeyMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(5, 5, 0, 0));
	DeferredMaterial meshTesterMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("meshTesterMaterial"));
	meshTesterMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks1_color"));
	meshTesterMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks1_roughness"));
	meshTesterMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks1_normal"));
	meshTesterMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	meshTesterMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(0.5, 0.5, 0, 0));
	meshTesterMaterial->SetValue("SurfaceProperties", "surface_metallicity", 0.5f);
	DeferredMaterial zylinder0Material = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("zylinder0Material"));
	zylinder0Material->SetTexture("colorMap", AssetManager::GetTexture("bricks2_color"));
	zylinder0Material->SetTexture("roughnessMap", AssetManager::GetTexture("bricks2_roughness"));
	zylinder0Material->SetTexture("normalMap", AssetManager::GetTexture("bricks2_normal"));
	zylinder0Material->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	DeferredMaterial sphere0Material = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("sphere0Material"));
	sphere0Material->SetTexture("colorMap", AssetManager::GetTexture("wood0_color"));
	sphere0Material->SetTexture("roughnessMap", AssetManager::GetTexture("wood0_roughness"));
	sphere0Material->SetTexture("normalMap", AssetManager::GetTexture("wood0_normal"));
	sphere0Material->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	sphere0Material->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(0.5, 0.5, 0, 0));
	ForwardMaterial transparentMaterial = AssetManager::AddMaterial(AssetManager::GetMaterial<ForwardMaterial>("pbrForward")->CopyWithDefaultBindings("transparentMaterial"));
	transparentMaterial->SetRenderMode(emberCommon::ForwardRenderMode::transparent);
	transparentMaterial->SetValue("SurfaceProperties", "surface_isLit", false);
	transparentMaterial->SetValue("SurfaceProperties", "surface_diffuseColor", Float4(1.0f, 1.0f, 1.0f, 0.125f));
	DeferredMaterial mirrorMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("mirrorMaterial"));
	mirrorMaterial->SetValue("SurfaceProperties", "surface_roughness", 0.0f);
	mirrorMaterial->SetValue("SurfaceProperties", "surface_metallicity", 1.0f);

	{// Camera:
		Entity& entity = *scene->CreateEntity("MainCamera").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(5.7867f, -6.1613f, 5.1195f));
		pTransform->SetRotation(EulerDegrees(45.5620f, 54.4469f, 62.9650f));

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(1000.0f);

		PostRenderEffects* pPostRenderEffects = entity.AddComponent<PostRenderEffects>().Get();
		CameraController* pCameraController = entity.AddComponent<CameraController>().Get();

		World::SetMainCamera(camera);
	}
	//{// Directional Light:
	//	Entity& entity = *scene->CreateEntity("DirectionalLight").Get();
	//	Float3 pos = Float3(0.0f, 3.0f, 0.0f);
	//	Float3 direction = Float3(-0.4f, 0.4f, -1.0f).Normalize();
	//	Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);
	//
	//	Transform* pTransform = entity.GetTransform().Get();
	//	pTransform->SetPosition(pos);
	//	pTransform->SetRotation(matrix);
	//
	//	DirectionalLight* pDirectionalLight = entity.AddComponent<DirectionalLight>().Get();
	//	pDirectionalLight->SetIntensity(0.2f);
	//	pDirectionalLight->SetColor(Float3::white);
	//	pDirectionalLight->SetShadowType(emberCommon::ShadowType::soft);
	//	pDirectionalLight->SetShadowCascadeCount(2);
	//	pDirectionalLight->SetDistributionFactor(0.5f);
	//	pDirectionalLight->SetDrawFrustum(false);
	//}
	{// PointLight:
		Entity& entity = *scene->CreateEntity("PointLight").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(1.1f, -1.5f, 0.14f));
		pTransform->SetRotation(EulerDegrees(3.0f, 6.0f, 9.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cubeSphere"));
		pMeshRenderer->SetMaterial(lightSourceMaterial0);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		PointLight* pPointLight = entity.AddComponent<PointLight>().Get();
		pPointLight->SetIntensity(20.0f);
		pPointLight->SetColor(Float3(1.0f, 1.0f, 1.0f));
		pPointLight->SetNearClip(0.2f);
		pPointLight->SetFarClip(20.0f);
		pPointLight->SetDrawFrustum(showLightFrustums);
		pPointLight->SetShadowType(emberCommon::ShadowType::hard);
	}
	{// SpotLight0:
		Entity& entity = *scene->CreateEntity("SpotLight0").Get();
		Float3 pos = Float3(-4.0f, 4.0f, 5.5f);
		Float3 direction = (Float3(0.0f, 8.3f, 3.0f) - pos).Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("spotLight"));
		pMeshRenderer->SetMaterial(lightSourceMaterial1);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		SpotLight* pSpotLight = entity.AddComponent<SpotLight>().Get();
		pSpotLight->SetColor(Float3::red);
		pSpotLight->SetIntensity(500.0f);
		pSpotLight->SetNearClip(1.1f);
		pSpotLight->SetFarClip(20.0f);
		pSpotLight->SetFov(Degrees(35.0f));
		pSpotLight->SetBlendStart(0.7f);
		pSpotLight->SetBlendEnd(0.9f);
		pSpotLight->SetDrawFrustum(showLightFrustums);
		pSpotLight->SetShadowType(emberCommon::ShadowType::hard);
	}
	{// SpotLight1:
		Entity& entity = *scene->CreateEntity("SpotLight1").Get();
		Float3 pos = Float3(0.0f, 4.0f, 5.5f);
		Float3 direction = (Float3(0.0f, 8.3f, 3.0f) - pos).Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("spotLight"));
		pMeshRenderer->SetMaterial(lightSourceMaterial2);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		SpotLight* pSpotLight = entity.AddComponent<SpotLight>().Get();
		pSpotLight->SetColor(Float3::green);
		pSpotLight->SetIntensity(500.0f);
		pSpotLight->SetNearClip(1.1f);
		pSpotLight->SetFarClip(20.0f);
		pSpotLight->SetFov(Degrees(35.0f));
		pSpotLight->SetBlendStart(0.7f);
		pSpotLight->SetBlendEnd(0.9f);
		pSpotLight->SetDrawFrustum(showLightFrustums);
		pSpotLight->SetShadowType(emberCommon::ShadowType::hard);
	}
	{// SpotLight2:
		Entity& entity = *scene->CreateEntity("SpotLight2").Get();
		Float3 pos = Float3(4.0f, 4.0f, 5.5f);
		Float3 direction = (Float3(0.0f, 8.3f, 3.0f) - pos).Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);

		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("spotLight"));
		pMeshRenderer->SetMaterial(lightSourceMaterial3);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);

		SpotLight* pSpotLight = entity.AddComponent<SpotLight>().Get();
		pSpotLight->SetColor(Float3::blue);
		pSpotLight->SetIntensity(500.0f);
		pSpotLight->SetNearClip(1.1f);
		pSpotLight->SetFarClip(20.0f);
		pSpotLight->SetFov(Degrees(35.0f));
		pSpotLight->SetBlendStart(0.7f);
		pSpotLight->SetBlendEnd(0.9f);
		pSpotLight->SetDrawFrustum(showLightFrustums);
		pSpotLight->SetShadowType(emberCommon::ShadowType::hard);
	}
	{// Skybox:
		Entity& entity = *scene->CreateEntity("Skybox").Get();
		entity.GetTransform()->SetRotation(EulerDegrees(90.0f, 0.0f, 0.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cube"));
		pMeshRenderer->SetMaterial(skyboxMaterial);
		pMeshRenderer->SetCastShadows(false);
		pMeshRenderer->SetReceiveShadows(false);
		pMeshRenderer->SetRaycastEnabled(false);
	}
	{ // Floor:
		Entity& entity = *scene->CreateEntity("Floor").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(0.0f, 0.0f, -0.5f));
		pTransform->SetScale(30.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(floorMaterial);
	}
	{ // Wall:
		Entity& entity = *scene->CreateEntity("Wall").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(0.0f, 10.0f, 2.5f));
		pTransform->SetScale(Float3(30.0f, 6.0f, 1.0f));
		pTransform->SetRotation(EulerDegrees(90.0f, 0.0f, 0.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(wallMaterial);
	}
	{// ThreeLeg:
		Entity& entity = *scene->CreateEntity("ThreeLeg").Get();
		entity.GetTransform()->SetPosition(Float3(-1.0f, -0.5f, 0.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("threeLeg"));
		pMeshRenderer->SetMaterial(pbrMaterial);
		pMeshRenderer->SetCastShadows(true);
		pMeshRenderer->SetReceiveShadows(true);
	}
	{// Susanne:
		Entity& entity = *scene->CreateEntity("Susanne").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(0.0f, 8.3f, 3.0f));
		pTransform->SetScale(0.66f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("monkey"));
		pMeshRenderer->SetMaterial(mirrorMaterial);

		SpinLocal* pSpinLocal = entity.AddComponent<SpinLocal>().Get();
	}
	{// MeshTester:
		Entity& entity = *scene->CreateEntity("MeshTester").Get();
		entity.GetTransform()->SetPosition(Float3(2.0f, 0.0f, 0.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cube"));
		pMeshRenderer->SetMaterial(meshTesterMaterial);

		MeshTester* pMeshTester = entity.AddComponent<MeshTester>().Get();
		pMeshTester->AddMesh(AssetManager::GetMesh("cube"));
		pMeshTester->AddMesh(AssetManager::GetMesh("quad"));
		pMeshTester->AddMesh(AssetManager::GetMesh("halfCube"));
		pMeshTester->AddMesh(AssetManager::GetMesh("cubeSphere"));
		pMeshTester->AddMesh(AssetManager::GetMesh("halfCubeSphere"));
		pMeshTester->AddMesh(AssetManager::GetMesh("capsule"));
		pMeshTester->AddMesh(AssetManager::GetMesh("disk"));
		pMeshTester->AddMesh(AssetManager::GetMesh("arcFlatUv"));
		pMeshTester->AddMesh(AssetManager::GetMesh("arcCurvedUv"));
		pMeshTester->AddMesh(AssetManager::GetMesh("coneSmooth"));
		pMeshTester->AddMesh(AssetManager::GetMesh("coneFlat"));
		pMeshTester->AddMesh(AssetManager::GetMesh("zylinderSmooth"));
		pMeshTester->AddMesh(AssetManager::GetMesh("zylinderFlat"));
		pMeshTester->AddMesh(AssetManager::GetMesh("arrowSmooth"));
		pMeshTester->AddMesh(AssetManager::GetMesh("arrowFlat"));
		pMeshTester->AddMesh(AssetManager::GetMesh("threeLeg"));
		pMeshTester->AddMesh(AssetManager::GetMesh("fourLeg"));
	}
	EntityHandle zylinderEntity;
	{// Zylinder:
		Entity& entity = *scene->CreateEntity("Zylinder").Get();
		zylinderEntity = entity.GetHandle();
		entity.GetTransform()->SetPosition(Float3(0.5f, 0.0f, 0.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("zylinderSmooth"));
		pMeshRenderer->SetMaterial(zylinder0Material);

		SpinLocal* pSpinLocal = entity.AddComponent<SpinLocal>().Get();
	}
	{// Sphere:
		Entity& entity = *scene->CreateEntity("Sphere").Get();
		entity.GetTransform()->SetPosition(Float3(-0.5f, -2.0f, 0.0f));
		entity.SetParent(zylinderEntity);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cubeSphere"));
		pMeshRenderer->SetMaterial(sphere0Material);

		SpinLocal* pSpinLocal = entity.AddComponent<SpinLocal>().Get();
	}
	{// Submesh test:
		const MeshResource* pCube = AssetManager::GetMesh("cube").Get();
		const MeshResource* pHalfCubeSphere = AssetManager::GetMesh("halfCubeSphere").Get();
		if (pCube != nullptr && pHalfCubeSphere != nullptr)
		{
			Entity& entity = *scene->CreateEntity("SubmeshTest").Get();
			entity.GetTransform()->SetPosition(Float3(3.5f, 0.0f, 0.0f));

			std::vector<MeshResource> subMeshes;
			subMeshes.reserve(2);
			subMeshes.emplace_back(pCube->Copy());
			subMeshes.emplace_back(pHalfCubeSphere->Copy().Translate(0.5f * Float3::up));
			Mesh submeshTest = AssetManager::AddMesh(MeshResource::Merge(subMeshes, "submeshTest", false));

			MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
			pMeshRenderer->SetMesh(submeshTest);
			pMeshRenderer->SetMaterials({meshTesterMaterial, sphere0Material});
		}
	}
	//{// Transparent quad:
	//	Entity& entity = *scene->CreateEntity("TransparentQuad").Get();
	//	Transform* pTransform = entity.GetTransform().Get();
	//	pTransform->SetPosition(Float3(0.66f, -1.33f, 1.0f));
	//	pTransform->SetRotation(EulerDegrees(60.0f, 0.0f, 0.0f));
	//
	//	MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
	//	pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
	//	pMeshRenderer->SetMaterial(transparentMaterial);
	//	pMeshRenderer->SetCastShadows(false);
	//	pMeshRenderer->SetReceiveShadows(false);
	//}
	//{// Mirror:
	//	Entity& entity = *scene->CreateEntity("Mirror").Get();
	//	Transform* pTransform = entity.GetTransform().Get();
	//	pTransform->SetPosition(Float3(-4.0f, 4.0f, 1.0f));
	//	pTransform->SetScale(Float3(1.0f, 2.0f, 2.0f));
	//	pTransform->SetRotation(EulerDegrees(30.0f, 90.0f, 00.0f));
	//
	//	MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
	//	pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
	//	pMeshRenderer->SetMaterial(mirrorMaterial);
	//	pMeshRenderer->SetCastShadows(false);
	//	pMeshRenderer->SetReceiveShadows(false);
	//}
}