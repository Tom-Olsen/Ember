#define SDL_MAIN_HANDLED
#include "application.h"
#include "emberEngine.h"
#include "profiler.h"
// Components:
#include "sphFluid2dCpu.h"
#include "sphFluid2dGpu.h"
#include "sphFluid3dGpu.h"
// Editor Windows:
#include "ssaoEditorWindow.h"
using namespace emberCore;
using namespace emberEcs;
using namespace fluidDynamics;



void Fluid2dCpuScene()
{
	SceneHandle scene = World::CreateScene("fluid2dCpuScene");
	{// Camera:
		Entity& entity = *scene->CreateEntity("mainCamera").Get();
		Float3 pos = Float3(0.0f, 0.0f, 17.0f);

		entity.GetTransform()->SetPosition(pos);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(200.0f);

		World::SetMainCamera(camera);
	}
	{ // Sph Fluid 2d Cpu:
		Entity& entity = *scene->CreateEntity("sphFluid2dCpu").Get();
		SphFluid2dCpu* pSphFluid2dCpu = entity.AddComponent<SphFluid2dCpu>().Get();
	}
}
void Fluid2dGpuScene()
{
	SceneHandle scene = World::CreateScene("fluid2dGpuScene");
	{// Camera:
		Entity& entity = *scene->CreateEntity("mainCamera").Get();
		Float3 pos = Float3(0.0f, 0.0f, 17.0f);

		entity.GetTransform()->SetPosition(pos);

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(100.0f);

		World::SetMainCamera(camera);
	}
	{ // Sph Fluid 2d Gpu:
		Entity& entity = *scene->CreateEntity("sphFluid2dGpu").Get();
		SphFluid2dGpu* pSphFluid2dGpu = entity.AddComponent<SphFluid2dGpu>().Get();
	}
}
void Fluid3dScene()
{
	SceneHandle scene = World::CreateScene("fluid3dScene");
	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	Texture skyboxTexture = AssetManager::GetTexture("skybox0");
	ForwardMaterial skyboxMaterial = AssetManager::GetMaterial<ForwardMaterial>("skybox");
	skyboxMaterial->SetTexture("colorMap", skyboxTexture);
	DeferredMaterial floorMaterial = AssetManager::GetMaterial<DeferredMaterial>("checkerBoard");
	DeferredMaterial cubeMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("cubeMaterial"));
	cubeMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks1_color"));
	cubeMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks1_roughness"));
	cubeMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks1_normal"));
	cubeMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	cubeMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(0.25f, 2.5f, 0, 0));
	DeferredMaterial susanneMaterial = AssetManager::AddMaterial(pbrMaterial->CopyWithDefaultBindings("wallMaterial"));
	susanneMaterial->SetTexture("colorMap", AssetManager::GetTexture("bricks0_color"));
	susanneMaterial->SetTexture("roughnessMap", AssetManager::GetTexture("bricks0_roughness"));
	susanneMaterial->SetTexture("normalMap", AssetManager::GetTexture("bricks0_normal"));
	susanneMaterial->SetValue("SurfaceProperties", "surface_roughness", 1.0f);
	susanneMaterial->SetValue("SurfaceProperties", "surface_scaleOffset", Float4(10, 2, 0, 0));

	{// Camera:
		Entity& entity = *scene->CreateEntity("Camera").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(17.3513f, -27.4224f, 0.9268f));
		pTransform->SetRotation(EulerDegrees(54.9628f, 80.8496f, 82.5193f));

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(100.0f);
		CameraController* pCameraController = entity.AddComponent<CameraController>().Get();

		World::SetMainCamera(camera);
	}
	{// Directional Light:
		Entity& entity = *scene->CreateEntity("DirectionalLight").Get();
		Float3 pos = 2.0f * Float3(-16.0f, -9.0f, 9.0f);
		Float3 direction = -pos.Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);
    
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);
    
		DirectionalLight* pDirectionalLight = entity.AddComponent<DirectionalLight>().Get();
		pDirectionalLight->SetIntensity(5.0f);
		pDirectionalLight->SetColor(Float3::white);
		pDirectionalLight->SetDrawFrustum(false);
		pDirectionalLight->SetShadowCascadeCount(1);
		pDirectionalLight->SetShadowType(emberCommon::ShadowType::soft);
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
		pTransform->SetPosition(Float3(0.0f, 0.0f, -9.9f));
		pTransform->SetScale(60.0f);

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(floorMaterial);
	}
	{// Cube:
		Entity& entity = *scene->CreateEntity("Cube").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(0.3395f, 13.8969f, -0.6801f));
		pTransform->SetRotation(EulerDegrees(0.0f, 25.5000f, 0.0000f));
		pTransform->SetScale(Float3(2.0f, 2.0f, 20.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("cube"));
		pMeshRenderer->SetMaterial(cubeMaterial);

		//DrawMeshData* pDrawMeshData = entity.AddComponent<DrawMeshData>().Get();
	}
	{// Susanne:
		Entity& entity = *scene->CreateEntity("Susanne").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(-20.2f, 0.0f, -5.0f));
		pTransform->SetScale(4.0f);
		pTransform->SetRotation(EulerDegrees(0.0f, 0.0f, 30.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("monkey"));
		pMeshRenderer->SetMaterial(susanneMaterial);
	}
	{ // Sph Fluid 3d Gpu:
		Entity& entity = *scene->CreateEntity("sphFluid3dGpu").Get();
		SphFluid3dGpu* pSphFluid3dGpu = entity.AddComponent<SphFluid3dGpu>().Get();
		pSphFluid3dGpu->SetEnvironmentMap(skyboxTexture);
		pSphFluid3dGpu->SetFluidBounds(RotatedBounds(Float3::zero, Float3(16.0f, 12.0f, 10.0f)));
	}
}
void Fluid3dSceneBig()
{
	SceneHandle scene = World::CreateScene("fluid3dSceneBig");
	// Materials:
	DeferredMaterial pbrMaterial = AssetManager::GetMaterial<DeferredMaterial>("pbrDeferredGeometry");
	Texture skyboxTexture = AssetManager::GetTexture("skybox0");
	ForwardMaterial skyboxMaterial = AssetManager::GetMaterial<ForwardMaterial>("skybox");
	skyboxMaterial->SetTexture("colorMap", skyboxTexture);
	DeferredMaterial floorMaterial = AssetManager::GetMaterial<DeferredMaterial>("checkerBoard");

	{// Camera:
		Entity& entity = *scene->CreateEntity("Camera").Get();
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(Float3(66.5733f, -76.2722f, 35.7424f));
		pTransform->SetRotation(EulerDegrees(45.6632f, 61.3948f, 68.7260f));

		ComponentHandle<Camera> camera = entity.AddComponent<Camera>();
		camera->SetFarClip(200.0f);
		CameraController* pCameraController = entity.AddComponent<CameraController>().Get();

		World::SetMainCamera(camera);
	}
	{// Directional Light:
		Entity& entity = *scene->CreateEntity("DirectionalLight").Get();
		Float3 pos = 2.0f * Float3(-16.0f, -9.0f, 9.0f);
		Float3 direction = -pos.Normalize();
		Float3x3 matrix = Float3x3::RotateFromTo(Float3::down, direction);
    
		Transform* pTransform = entity.GetTransform().Get();
		pTransform->SetPosition(pos);
		pTransform->SetRotation(matrix);
    
		DirectionalLight* pDirectionalLight = entity.AddComponent<DirectionalLight>().Get();
		pDirectionalLight->SetIntensity(5.0f);
		pDirectionalLight->SetColor(Float3::white);
		pDirectionalLight->SetDrawFrustum(false);
		pDirectionalLight->SetShadowCascadeCount(3);
		pDirectionalLight->SetShadowType(emberCommon::ShadowType::soft);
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
		pTransform->SetPosition(Float3(0.0f, 0.0f, 0.0f));
		pTransform->SetScale(Float3(140.0f, 100.0f, 1.0f));

		MeshRenderer* pMeshRenderer = entity.AddComponent<MeshRenderer>().Get();
		pMeshRenderer->SetMesh(AssetManager::GetMesh("quad"));
		pMeshRenderer->SetMaterial(floorMaterial);
	}
	{ // Sph Fluid 3d Gpu:
		Entity& entity = *scene->CreateEntity("sphFluid3dGpu").Get();
		SphFluid3dGpu* pSphFluid3dGpu = entity.AddComponent<SphFluid3dGpu>().Get();
		pSphFluid3dGpu->SetEnvironmentMap(skyboxTexture);
		pSphFluid3dGpu->SetFluidBounds(RotatedBounds(Float3(0.0f, 0.0f, 20.0f), Float3(60.0f, 40.0f, 20.0f)));
		pSphFluid3dGpu->SetParticleCount(1000000);
		pSphFluid3dGpu->SetInitialDistributionRadius(19.0f);
		pSphFluid3dGpu->SetInitialDistributionPosition(Float3(-30.0f, 0.0f, 19.0f));
		pSphFluid3dGpu->SetRenderMode(SphFluid3dGpu::RenderMode::particles);
		pSphFluid3dGpu->SetPhysicsTimeScale(1.4f);
	}
}



int main()
{
	// VS debugging (windows only=MSVC compiler):
	#ifdef _MSC_VER
		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	#endif

	// Profiler:
	emberTaskSystem::profiler::Session& session = emberTaskSystem::profiler::Session::Get();
	session.Start("profiling", "profilingResults");
	{
		// Initialization:
		emberApplication::Application::CreateInfo appCreateInfo = {};
		appCreateInfo.vSyncEnabled = false;
		appCreateInfo.framesInFlight = 2;
		appCreateInfo.msaaSampleCount = emberCommon::MsaaSampleCount::sampleCount04;
		appCreateInfo.windowWidth  = 3840; //2560; //1920;
		appCreateInfo.windowHeight = 2160; //1440; //1080;
		appCreateInfo.renderWidth  = 2560; //1280;
		appCreateInfo.renderHeight = 1440; //720;
		appCreateInfo.maxDirectionalLights = 4; // one directional light with four shadow cascades.
		appCreateInfo.maxPositionalLights = 6;  // single point light or 6 spot lights.
		appCreateInfo.shadowMapResolution = 1024;
		emberApplication::Application::Init(appCreateInfo);

		// Load project shader assets:
		const std::filesystem::path shadersDirectory = std::filesystem::path(PROJECT_SHADERS_DIR).make_preferred();
		AssetManager::LoadMaterialAssets(shadersDirectory / "materialAssets");
		AssetManager::LoadComputeShaderAssets(shadersDirectory / "computeShaderAssets");

		// Configure shared fluid materials once:
		ForwardMaterial particleMaterial = AssetManager::GetMaterial<ForwardMaterial>("particle3d");
		particleMaterial->SetShadowMaterial(AssetManager::GetMaterial<ShadowMaterial>("particle3dShadow"));
		ForwardMaterial volumeMaterial = AssetManager::GetMaterial<ForwardMaterial>("volumeRaycast");
		volumeMaterial->SetCullMode(emberCommon::CullMode::front);	// Draw the back faces so the volume is visible from inside.
		ForwardMaterial transparentMaterial = AssetManager::AddMaterial(AssetManager::GetMaterial<ForwardMaterial>("pbrForward")->CopyWithDefaultBindings("transparentMaterial"));
		transparentMaterial->SetRenderMode(emberCommon::ForwardRenderMode::transparent);
		transparentMaterial->SetValue("SurfaceProperties", "surface_isLit", false);
		transparentMaterial->SetValue("SurfaceProperties", "surface_diffuseColor", Float4(1.0f, 1.0f, 1.0f, 0.125f));

		// Create scene:
		emberApplication::Application::GetSsaoEditorWindow()->GetSsao().SetSsaoMode(emberCore::Ssao::SsaoMode::off);
		//Fluid2dCpuScene();
		//Fluid2dGpuScene();
		Fluid3dScene();
		//Fluid3dSceneBig();

		// Run app:
		emberApplication::Application::Run();

		// App shutdown:
		emberApplication::Application::Clear();
	}
	emberTaskSystem::profiler::Session::Get().End();

	// Runtime analysis:
	session.PrintSessionStats();

	return 0;
}