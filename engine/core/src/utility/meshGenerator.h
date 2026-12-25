#pragma once
#include "emberCoreExport.h"
#include "emberMath.h"
#include "mesh.h"
#include <string>



namespace emberCore
{
	namespace MeshGenerator
	{
		MeshResource EMBER_CORE_API Triangle(Float3 a, Float3 b, Float3 c, const std::string& name = "");

		MeshResource EMBER_CORE_API Quad();
		MeshResource EMBER_CORE_API UnitQuadTwoSided();
		MeshResource EMBER_CORE_API FullScreenRenderQuad();
		MeshResource EMBER_CORE_API ClockwiseQuad(Float3 a, Float3 b, Float3 c, Float3 d, const std::string& name = "");
		MeshResource EMBER_CORE_API Grid(int resolutionX, int resolutionY, const std::string& name = "");

		MeshResource EMBER_CORE_API Cube(int gridResolution = 1);
		MeshResource EMBER_CORE_API HalfCube(int gridResolution = 1);

		MeshResource EMBER_CORE_API CubeSphere(float radius, int gridResolution, const std::string& name = "");
		MeshResource EMBER_CORE_API HalfCubeSphere(float radius, int gridResolution, const std::string& name = "");

		MeshResource EMBER_CORE_API Capsule(float radius, float height, int gridResolution, const std::string& name = "");

		MeshResource EMBER_CORE_API Disk(float radius, int cornerCount, const std::string& name = "");

		MeshResource EMBER_CORE_API ArcFlatUv(float radius0, float radius1, Degrees angle, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ArcCurvedUv(float radius0, float radius1, Degrees angle, int cornerCount, const std::string& name = "");

		MeshResource EMBER_CORE_API ConeMantleSmooth(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ConeMantleFlat(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ConeSmooth(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ConeFlat(float radius, float height, int cornerCount, const std::string& name = "");

		MeshResource EMBER_CORE_API ZylinderMantleSmooth(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ZylinderMantleFlat(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ZylinderSmooth(float radius, float height, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ZylinderFlat(float radius, float height, int cornerCount, const std::string& name = "");

		MeshResource EMBER_CORE_API ArrowSmooth(Float3 direction, float bodyHeight, float bodyRadius, float headHeight, float headRadius, int cornerCount, const std::string& name = "");
		MeshResource EMBER_CORE_API ArrowFlat(Float3 direction, float bodyHeight, float bodyRadius, float headHeight, float headRadius, int cornerCount, const std::string& name = "");

		MeshResource EMBER_CORE_API ThreeLeg();
		MeshResource EMBER_CORE_API FourLeg();

		MeshResource EMBER_CORE_API Camera();
		MeshResource EMBER_CORE_API Frame(float radius, const Float3& lengths);

        MeshResource EMBER_CORE_API TranslateHandleFrame(float width, float length, Float4 colorX = Float4::red, Float4 colorY = Float4::green, Float4 colorZ = Float4::blue);
	};
}