#include "meshGenerator.h"
#include "logger.h"
#include <algorithm>



namespace emberCore
{
	namespace MeshGenerator
	{
		MeshResource Triangle(Float3 a, Float3 b, Float3 c, const std::string& name)
		{
			MeshResource mesh(name);

			std::vector<Float3> positions;
			positions.emplace_back(a);
			positions.emplace_back(b);
			positions.emplace_back(c);

			Float3 normal = Float3::Cross(b - a, c - a).Normalize();
			std::vector<Float3> normals;
			normals.emplace_back(normal);
			normals.emplace_back(normal);
			normals.emplace_back(normal);

			std::vector<Float4> uvs;
			uvs.emplace_back(0.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(0.0f, 1.0f, 0.0f, 0.0f);

			std::vector<Uint3> triangles;
			triangles.emplace_back(Uint3(0, 1, 2));

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}

		MeshResource Quad()
		{
			MeshResource mesh("quad");

			std::vector<Float3> positions;
			positions.emplace_back(-0.5f, -0.5f, 0.0f);
			positions.emplace_back(-0.5f, 0.5f, 0.0f);
			positions.emplace_back(0.5f, -0.5f, 0.0f);
			positions.emplace_back(0.5f, 0.5f, 0.0f);

			std::vector<Float3> normals;
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);

			std::vector<Float4> uvs;
			uvs.emplace_back(0.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(0.0f, 1.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 1.0f, 0.0f, 0.0f);

			std::vector<Uint3> triangles;
			triangles.emplace_back(Uint3(0, 2, 1));
			triangles.emplace_back(Uint3(1, 2, 3));

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource UnitQuadTwoSided()
		{
			std::vector<MeshResource> faces;
			faces.reserve(2);
			faces.emplace_back(std::move(Quad()));
			faces.emplace_back(std::move(Quad().Rotate(Float4x4::rot180x)));
			return MeshResource::Merge(faces, "unitQuadTwoSided", true);
		}
		MeshResource FullScreenRenderQuad()
		{
			MeshResource mesh("fullScreenRenderQuad");

			std::vector<Float3> positions;
			positions.emplace_back(-1.0f, -1.0f, 0.0f);
			positions.emplace_back(-1.0f,  1.0f, 0.0f);
			positions.emplace_back( 1.0f, -1.0f, 0.0f);
			positions.emplace_back( 1.0f,  1.0f, 0.0f);

			std::vector<Float3> normals;
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);
			normals.emplace_back(0.0f, 0.0f, 1.0f);

			std::vector<Float4> uvs;
			uvs.emplace_back(0.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(0.0f, 1.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 1.0f, 0.0f, 0.0f);

			std::vector<Uint3> triangles;
			triangles.emplace_back(Uint3(0, 2, 1));
			triangles.emplace_back(Uint3(1, 2, 3));

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource ClockwiseQuad(Float3 a, Float3 b, Float3 c, Float3 d, const std::string& name)
		{
			MeshResource mesh(name);

			std::vector<Float3> positions;
			positions.emplace_back(a);
			positions.emplace_back(b);
			positions.emplace_back(c);
			positions.emplace_back(d);

			Float3 normal = Float3::Cross(c - a, b - a).Normalize();
			std::vector<Float3> normals;
			normals.emplace_back(normal);
			normals.emplace_back(normal);
			normals.emplace_back(normal);
			normals.emplace_back(normal);

			std::vector<Float4> uvs;
			uvs.emplace_back(0.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 0.0f, 0.0f, 0.0f);
			uvs.emplace_back(1.0f, 1.0f, 0.0f, 0.0f);
			uvs.emplace_back(0.0f, 1.0f, 0.0f, 0.0f);

			std::vector<Uint3> triangles;
			triangles.emplace_back(Uint3(0, 3, 1));
			triangles.emplace_back(Uint3(1, 3, 2));

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource Grid(int resolutionX, int resolutionY, const std::string& name)
		{
			MeshResource mesh(name);

			std::vector<Float3> positions;
			std::vector<Float3> normals;
			std::vector<Float4> uvs;
			std::vector<Uint3> triangles;

			for (int j = 0; j < resolutionY; j++)
			{
				float v = j / (resolutionY - 1.0f);
				float y = v - 0.5f;
				for (int i = 0; i < resolutionX; i++)
				{
					float u = i / (resolutionX - 1.0f);
					float x = u - 0.5f;
					positions.emplace_back(x, y, 0.0f);
					normals.emplace_back(0.0f, 0.0f, 1.0f);
					uvs.emplace_back(u, v, 0.0f, 0.0f);
				}
			}

			for (int i = 0; i < resolutionX - 1; i++)
			{
				for (int j = 0; j < resolutionY - 1; j++)
				{
					int t0 = i + j * resolutionX;
					int t1 = i + (j + 1) * resolutionX;
					int t2 = i + 1 + j * resolutionX;
					int t3 = i + 1 + (j + 1) * resolutionX;
					triangles.emplace_back(Uint3(t0, t2, t1));
					triangles.emplace_back(Uint3(t2, t3, t1));
				}
			}

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}

		MeshResource Cube(int gridResolution)
		{
			gridResolution = std::max(1, gridResolution);
			int vertexResolution = gridResolution + 1;
			uint32_t vertexCount = static_cast<uint32_t>(6 * vertexResolution * vertexResolution);
			uint32_t triangleCount = static_cast<uint32_t>(12 * gridResolution * gridResolution);

			struct CubeFace
			{
				Float3 p00;
				Float3 uDirection;
				Float3 vDirection;
				Float3 normal;
				Float3 tangent;
			};

			CubeFace faces[6] =
			{
				{ Float3( 0.5f,  0.5f, -0.5f), Float3( 0.0f, -1.0f,  0.0f), Float3( 0.0f,  0.0f,  1.0f), Float3::right, Float3::back },
				{ Float3(-0.5f, -0.5f, -0.5f), Float3( 0.0f,  1.0f,  0.0f), Float3( 0.0f,  0.0f,  1.0f), Float3::left, Float3::forward },
				{ Float3(-0.5f,  0.5f, -0.5f), Float3( 1.0f,  0.0f,  0.0f), Float3( 0.0f,  0.0f,  1.0f), Float3::forward, Float3::right },
				{ Float3( 0.5f, -0.5f, -0.5f), Float3(-1.0f,  0.0f,  0.0f), Float3( 0.0f,  0.0f,  1.0f), Float3::back, Float3::left },
				{ Float3( 0.5f, -0.5f,  0.5f), Float3(-1.0f,  0.0f,  0.0f), Float3( 0.0f,  1.0f,  0.0f), Float3::up, Float3::left },
				{ Float3(-0.5f, -0.5f, -0.5f), Float3( 1.0f,  0.0f,  0.0f), Float3( 0.0f,  1.0f,  0.0f), Float3::down, Float3::right }
			};

			MeshResource mesh("cube");
			std::vector<Float3> positions;	positions.reserve(vertexCount);
			std::vector<Float3> normals;	normals.reserve(vertexCount);
			std::vector<Float3> tangents;	tangents.reserve(vertexCount);
			std::vector<Float4> uvs;		uvs.reserve(vertexCount);
			std::vector<Uint3> triangles;	triangles.reserve(triangleCount);

			for (int faceIndex = 0; faceIndex < 6; faceIndex++)
			{
				const CubeFace& face = faces[faceIndex];
				uint32_t faceVertexStart = static_cast<uint32_t>(positions.size());

				// AddFaceVertices:
				for (int j = 0; j < vertexResolution; j++)
				{
					float v = j / static_cast<float>(gridResolution);
					for (int i = 0; i < vertexResolution; i++)
					{
						float u = i / static_cast<float>(gridResolution);
						positions.emplace_back(face.p00 + u * face.uDirection + v * face.vDirection);
						normals.emplace_back(face.normal);
						tangents.emplace_back(face.tangent);
						uvs.emplace_back(u, v, 0.0f, 0.0f);
					}
				}

				// AddFaceTriangles:
				for (int j = 0; j < gridResolution; j++)
				{
					for (int i = 0; i < gridResolution; i++)
					{
						uint32_t t00 = faceVertexStart + static_cast<uint32_t>(i + j * vertexResolution);
						uint32_t t10 = t00 + 1;
						uint32_t t01 = t00 + static_cast<uint32_t>(vertexResolution);
						uint32_t t11 = t01 + 1;
						triangles.emplace_back(t00, t01, t10);
						triangles.emplace_back(t10, t01, t11);
					}
				}
			}

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.tangents = std::move(tangents),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			return mesh;
		}
		MeshResource HalfCube(int gridResolution)
		{
			gridResolution = std::max(1, gridResolution);
			int vertexResolution = gridResolution + 1;
			uint32_t vertexCount = static_cast<uint32_t>(5 * vertexResolution * vertexResolution);
			uint32_t triangleCount = static_cast<uint32_t>(10 * gridResolution * gridResolution);

			struct CubeFace
			{
				Float3 p00;
				Float3 uDirection;
				Float3 vDirection;
				Float3 normal;
				Float3 tangent;
				float vOffset;
				float vScale;
			};

			CubeFace faces[5] =
			{
				{ Float3( 0.5f,  0.5f,  0.0f), Float3( 0.0f, -1.0f,  0.0f), Float3( 0.0f,  0.0f,  0.5f), Float3::right, Float3::back,    0.5f, 0.5f },
				{ Float3(-0.5f, -0.5f,  0.0f), Float3( 0.0f,  1.0f,  0.0f), Float3( 0.0f,  0.0f,  0.5f), Float3::left, Float3::forward, 0.5f, 0.5f },
				{ Float3(-0.5f,  0.5f,  0.0f), Float3( 1.0f,  0.0f,  0.0f), Float3( 0.0f,  0.0f,  0.5f), Float3::forward, Float3::right, 0.5f, 0.5f },
				{ Float3( 0.5f, -0.5f,  0.0f), Float3(-1.0f,  0.0f,  0.0f), Float3( 0.0f,  0.0f,  0.5f), Float3::back, Float3::left,    0.5f, 0.5f },
				{ Float3( 0.5f, -0.5f,  0.5f), Float3(-1.0f,  0.0f,  0.0f), Float3( 0.0f,  1.0f,  0.0f), Float3::up, Float3::left,      0.0f, 1.0f }
			};

			MeshResource mesh("halfCube");
			std::vector<Float3> positions;	positions.reserve(vertexCount);
			std::vector<Float3> normals;	normals.reserve(vertexCount);
			std::vector<Float3> tangents;	tangents.reserve(vertexCount);
			std::vector<Float4> uvs;		uvs.reserve(vertexCount);
			std::vector<Uint3> triangles;	triangles.reserve(triangleCount);

			for (int faceIndex = 0; faceIndex < 5; faceIndex++)
			{
				const CubeFace& face = faces[faceIndex];
				uint32_t faceVertexStart = static_cast<uint32_t>(positions.size());

				// AddFaceVertices:
				for (int j = 0; j < vertexResolution; j++)
				{
					float v = j / static_cast<float>(gridResolution);
					for (int i = 0; i < vertexResolution; i++)
					{
						float u = i / static_cast<float>(gridResolution);
						positions.emplace_back(face.p00 + u * face.uDirection + v * face.vDirection);
						normals.emplace_back(face.normal);
						tangents.emplace_back(face.tangent);
						uvs.emplace_back(u, face.vOffset + face.vScale * v, 0.0f, 0.0f);
					}
				}

				// AddFaceTriangles:
				for (int j = 0; j < gridResolution; j++)
				{
					for (int i = 0; i < gridResolution; i++)
					{
						uint32_t t00 = faceVertexStart + static_cast<uint32_t>(i + j * vertexResolution);
						uint32_t t10 = t00 + 1;
						uint32_t t01 = t00 + static_cast<uint32_t>(vertexResolution);
						uint32_t t11 = t01 + 1;
						triangles.emplace_back(t00, t01, t10);
						triangles.emplace_back(t10, t01, t11);
					}
				}
			}

			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.tangents = std::move(tangents),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			return mesh;
		}

		MeshResource CubeSphere(float radius, int gridResolution, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			MeshResource mesh = Cube(gridResolution);
            
			mesh.SetName(name);
			mesh.Spherify(1.0f, radius);
			return mesh;
		}
		MeshResource HalfCubeSphere(float radius, int gridResolution, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			MeshResource mesh = HalfCube(gridResolution);
            
			mesh.SetName(name);
			mesh.Spherify(1.0f, radius);
			return mesh;
		}
        
		MeshResource Capsule(float radius, float height, int gridResolution, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			height = std::max(0.0f, height);
			gridResolution = std::max(1, gridResolution);

			std::vector<MeshResource> meshes;
			meshes.reserve(height > 0.0f ? 3 : 2);
			meshes.emplace_back(HalfCubeSphere(radius, gridResolution, name + "Top").Translate(0.5f * height * Float3::up));
			meshes.emplace_back(HalfCubeSphere(radius, gridResolution, name + "Bottom").Rotate(Float4x4::rot180x).Translate(0.5f * height * Float3::down));

			if (height > 0.0f)
			{
				int vertexResolution = gridResolution + 1;
				uint32_t vertexCount = static_cast<uint32_t>(4 * vertexResolution * vertexResolution);
				uint32_t triangleCount = static_cast<uint32_t>(8 * gridResolution * gridResolution);

				struct CapsuleSide
				{
					Float3 p00;
					Float3 uDirection;
				};

				CapsuleSide sides[4] =
				{
					{ Float3( 0.5f,  0.5f, 0.0f), Float3( 0.0f, -1.0f, 0.0f) },
					{ Float3(-0.5f, -0.5f, 0.0f), Float3( 0.0f,  1.0f, 0.0f) },
					{ Float3(-0.5f,  0.5f, 0.0f), Float3( 1.0f,  0.0f, 0.0f) },
					{ Float3( 0.5f, -0.5f, 0.0f), Float3(-1.0f,  0.0f, 0.0f) }
				};

				MeshResource body(name + "Body");
				std::vector<Float3> positions;	positions.reserve(vertexCount);
				std::vector<Float3> normals;	normals.reserve(vertexCount);
				std::vector<Float3> tangents;	tangents.reserve(vertexCount);
				std::vector<Float4> uvs;		uvs.reserve(vertexCount);
				std::vector<Uint3> triangles;	triangles.reserve(triangleCount);

				for (int sideIndex = 0; sideIndex < 4; sideIndex++)
				{
					const CapsuleSide& side = sides[sideIndex];
					uint32_t sideVertexStart = static_cast<uint32_t>(positions.size());

					// AddSideVertices:
					for (int j = 0; j < vertexResolution; j++)
					{
						float v = j / static_cast<float>(gridResolution);
						float z = height * (v - 0.5f);
						for (int i = 0; i < vertexResolution; i++)
						{
							float u = i / static_cast<float>(gridResolution);
							Float3 cubePoint = side.p00 + u * side.uDirection;
							Float3 normal = Float3(cubePoint.x, cubePoint.y, 0.0f).Normalize();
							Float3 tangent = (side.uDirection - Float3::Dot(side.uDirection, normal) * normal).Normalize();
							positions.emplace_back(radius * normal + z * Float3::up);
							normals.emplace_back(normal);
							tangents.emplace_back(tangent);
							uvs.emplace_back(u, v, 0.0f, 0.0f);
						}
					}

					// AddSideTriangles:
					for (int j = 0; j < gridResolution; j++)
					{
						for (int i = 0; i < gridResolution; i++)
						{
							uint32_t t00 = sideVertexStart + static_cast<uint32_t>(i + j * vertexResolution);
							uint32_t t10 = t00 + 1;
							uint32_t t01 = t00 + static_cast<uint32_t>(vertexResolution);
							uint32_t t11 = t01 + 1;
							triangles.emplace_back(t00, t01, t10);
							triangles.emplace_back(t10, t01, t11);
						}
					}
				}

				body.MoveGeometry({
					.positions = std::move(positions),
					.normals = std::move(normals),
					.tangents = std::move(tangents),
					.uvs = std::move(uvs),
					.triangles = std::move(triangles) });
				meshes.emplace_back(std::move(body));
			}

			return MeshResource::Merge(meshes, name, true);
		}

		MeshResource Disk(float radius, int cornerCount, const std::string& name)
		{
			cornerCount = std::max(3, cornerCount);
			std::vector<Float3> positions;	positions.reserve(cornerCount + 1);
			std::vector<Float3> normals;	normals.reserve(cornerCount + 1);
			std::vector<Float4> uvs;		uvs.reserve(cornerCount + 1);
			std::vector<Uint3> triangles;	triangles.reserve(cornerCount);

			// Per vertex data:
			Radians dAlpha(2.0f * math::pi / cornerCount);
			for (int i = 0; i < cornerCount; i++)
			{
				Radians alpha = i * dAlpha;
				float x = math::Cos(alpha);
				float y = math::Sin(alpha);
				positions.push_back(Float3(radius * x, radius * y, 0.0f));
				normals.push_back(Float3(0.0f, 0.0f, 1.0f));
				uvs.push_back(Float4(0.5f * (x + 1.0f), 0.5f * (y + 1.0f), 0.0f, 0.0f));
			}
			positions.push_back(Float3(0.0f));
			normals.push_back(Float3(0.0f, 0.0f, 1.0f));
			uvs.push_back(Float4(0.5f, 0.5f, 0.0f, 0.0f));

			// Triangles:
			for (int i = 0; i < cornerCount - 1; i++)
				triangles.push_back(Uint3(i, i + 1, cornerCount));
			triangles.push_back(Uint3(0, cornerCount, cornerCount - 1));

			MeshResource mesh(name);
			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}

		MeshResource ArcFlatUv(float radius0, float radius1, Degrees angle, int cornerCount, const std::string& name)
		{
			// Validate input values:
			angle = Degrees(math::Clamp(angle.value, 0.0f, 360.0f));
			cornerCount = std::max(2, cornerCount);
			radius0 = std::max(1e-8f, radius0);
			if (radius0 > radius1)
				std::swap(radius0, radius1);

			std::vector<Float3> positions;	positions.reserve(2 * cornerCount);
			std::vector<Float3> normals;	normals.reserve(2 * cornerCount);
			std::vector<Float4> uvs;		uvs.reserve(2 * cornerCount);
			std::vector<Uint3> triangles;	triangles.reserve(2 * (cornerCount - 1));

			// Per vertex data:
			Radians dAlpha = angle.ToRadians() / (cornerCount - 1.0f);
			for (int i = 0; i < cornerCount; i++)
			{
				float x = math::Cos(i * dAlpha);
				float y = math::Sin(i * dAlpha);
				positions.push_back(radius0 * Float3(x, y, 0.0f));
				positions.push_back(radius1 * Float3(x, y, 0.0f));
				normals.push_back(Float3(0.0f, 0.0f, 1.0f));
				normals.push_back(Float3(0.0f, 0.0f, 1.0f));
				float ratio = radius0 / radius1;
				uvs.push_back(Float4(0.5f * (ratio * x + 1.0f), 0.5f * (ratio * y + 1.0f), 0.0f, 0.0f));
				uvs.push_back(Float4(0.5f * (x + 1.0f), 0.5f * (y + 1.0f), 0.0f, 0.0f));
			}

			// Triangles:
			for (int i = 0; i < 2 * (cornerCount - 1); i += 2)
			{
				triangles.push_back(Uint3(i, i + 1, i + 2));
				triangles.push_back(Uint3(i + 1, i + 3, i + 2));
			}

			MeshResource mesh(name);
			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource ArcCurvedUv(float radius0, float radius1, Degrees angle, int cornerCount, const std::string& name)
		{
			// Validate input values:
			angle = Degrees(math::Clamp(angle.value, 0.0f, 360.0f));
			cornerCount = std::max(2, cornerCount);
			radius0 = std::max(1e-8f, radius0);
			if (radius0 > radius1)
				std::swap(radius0, radius1);

			std::vector<Float3> positions;	positions.reserve(2 * cornerCount);
			std::vector<Float3> normals;	normals.reserve(2 * cornerCount);
			std::vector<Float4> uvs;		uvs.reserve(2 * cornerCount);
			std::vector<Uint3> triangles;	triangles.reserve(2 * (cornerCount - 1));

			// Per vertex data:
			float duv = 1.0f / (cornerCount - 1.0f);
			Radians dAlpha = angle.ToRadians() / (cornerCount - 1.0f);
			for (int i = 0; i < cornerCount; i++)
			{
				float x = math::Cos(i * dAlpha);
				float y = math::Sin(i * dAlpha);
				positions.push_back(radius0 * Float3(x, y, 0.0f));
				positions.push_back(radius1 * Float3(x, y, 0.0f));
				normals.push_back(Float3(0.0f, 0.0f, 1.0f));
				normals.push_back(Float3(0.0f, 0.0f, 1.0f));
				float ratio = radius0 / radius1;
				uvs.push_back(Float4(0.0f, i * duv, 0.0f, 0.0f));
				uvs.push_back(Float4(1.0f, i * duv, 0.0f, 0.0f));
			}

			// Triangles:
			for (int i = 0; i < 2 * (cornerCount - 1); i += 2)
			{
				triangles.push_back(Uint3(i, i + 1, i + 2));
				triangles.push_back(Uint3(i + 1, i + 3, i + 2));
			}

			MeshResource mesh(name);
			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}

		MeshResource ConeMantleSmooth(float radius, float height, int cornerCount, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			height = std::max(1e-8f, height);
			cornerCount = std::max(3, cornerCount);

			std::vector<Float3> positions;	positions.reserve(cornerCount + 2);
			std::vector<Float3> normals;	normals.reserve(cornerCount + 2);
			std::vector<Float4> uvs;		uvs.reserve(cornerCount + 2);
			std::vector<Uint3> triangles;	triangles.reserve(3 * cornerCount);

			Radians dAlpha(2.0f * math::pi / cornerCount);
			for (int i = 0; i < cornerCount + 1; i++)
			{
				Radians alpha = i * dAlpha;
				float x = math::Cos(alpha);
				float y = math::Sin(alpha);
				positions.push_back(Float3(radius * x, radius * y, 0.0f));

				float normalX = 1.0f / static_cast<float>(sqrt(pow(height / radius, 2) + 1.0f));
				float normalY = normalX * height / radius;
				normals.push_back(Float3(normalY * x, normalY * y, normalX));

				uvs.push_back(Float4(0.5f * (x + 1.0f), 0.5f * (y + 1.0f), 0.0f, 0.0f));
			}
			positions.push_back(Float3(0.0f, 0.0f, height));
			normals.push_back(Float3(0.0f, 0.0f, 1.0f));
			uvs.push_back(Float4(0.5f, 0.5f, 0.0f, 0.0f));

			for (int i = 0; i < cornerCount; i++)
				triangles.push_back(Uint3(i, i + 1, cornerCount + 1));

			MeshResource mesh(name);
			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource ConeMantleFlat(float radius, float height, int cornerCount, const std::string& name)
		{
			std::vector<MeshResource> faces;
			faces.reserve(cornerCount);
			std::vector<Float4> uvs(3);

			Radians dAlpha(2.0f * math::pi / cornerCount);
			for (int i = 0; i < cornerCount; i++)
			{
				Radians alpha0 = i * dAlpha;
				Radians alpha1 = (i + 1) % cornerCount * dAlpha;
				float x0 = math::Cos(alpha0);
				float x1 = math::Cos(alpha1);
				float y0 = math::Sin(alpha0);
				float y1 = math::Sin(alpha1);

				Float3 a = radius * Float3(x0, y0, 0.0f);
				Float3 b = radius * Float3(x1, y1, 0.0f);
				Float3 c = Float3(0.0f, 0.0f, height);
				MeshResource face = Triangle(a, b, c, "");
				uvs[0] = Float4(0.5f * (x0 + 1.0f), 0.5f * (y0 + 1.0f), 0.0f, 0.0f);
				uvs[1] = Float4(0.5f * (x1 + 1.0f), 0.5f * (y1 + 1.0f), 0.0f, 0.0f);
				uvs[2] = Float4(0.5f, 0.5f, 0.0f, 0.0f);
				face.ModifyUVs([&uvs](std::span<Float4> faceUvs) { std::copy(uvs.begin(), uvs.end(), faceUvs.begin()); });

				faces.emplace_back(std::move(face));
			}

			return MeshResource::Merge(faces, name, true);
		}
		MeshResource ConeSmooth(float radius, float height, int cornerCount, const std::string& name)
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(2);
			meshes.emplace_back(std::move(ConeMantleSmooth(radius, height, cornerCount, "coneSmooth0")));
			meshes.emplace_back(std::move(Disk(radius, cornerCount, "coneSmooth1").Rotate(Float3x3::rot180x)));
			return MeshResource::Merge(meshes, name, true);
		}
		MeshResource ConeFlat(float radius, float height, int cornerCount, const std::string& name)
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(2);
			meshes.emplace_back(std::move(ConeMantleFlat(radius, height, cornerCount, "coneFlat0")));
			meshes.emplace_back(std::move(Disk(radius, cornerCount, "coneFlat1").Rotate(Float3x3::rot180x)));
			return MeshResource::Merge(meshes, name, true);
		}

		MeshResource ZylinderMantleSmooth(float radius, float height, int cornerCount, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			height = std::max(1e-8f, height);
			cornerCount = std::max(3, cornerCount);

			std::vector<Float3> positions;	positions.reserve(2 * (cornerCount + 1));
			std::vector<Float3> normals;	normals.reserve(2 * (cornerCount + 1));
			std::vector<Float4> uvs;		uvs.reserve(2 * (cornerCount + 1));
			std::vector<Uint3> triangles;	triangles.reserve(2 * cornerCount);

			Radians dAlpha(2.0f * math::pi / cornerCount);
			for (int i = 0; i < cornerCount + 1; i++)
			{
				Radians alpha = i * dAlpha;
				float x = math::Cos(alpha);
				float y = math::Sin(alpha);
				positions.push_back(Float3(radius * x, radius * y, -0.5f * height));
				positions.push_back(Float3(radius * x, radius * y, 0.5f * height));

				normals.push_back(Float3(x, y, 0.0f));
				normals.push_back(Float3(x, y, 0.0f));

				float u = i / (float)cornerCount;
				uvs.push_back(Float4(u, 0.0f, 0.0f, 0.0f));
				uvs.push_back(Float4(u, 1.0f, 0.0f, 0.0f));
			}

			for (int i = 0; i < 2 * cornerCount; i += 2)
			{
				triangles.push_back(Uint3(i, i + 2, i + 1));
				triangles.push_back(Uint3(i + 1, i + 2, i + 3));
			}

			MeshResource mesh(name);
			mesh.MoveGeometry({
				.positions = std::move(positions),
				.normals = std::move(normals),
				.uvs = std::move(uvs),
				.triangles = std::move(triangles) });
			mesh.ComputeTangents();
			return mesh;
		}
		MeshResource ZylinderMantleFlat(float radius, float height, int cornerCount, const std::string& name)
		{
			radius = std::max(1e-8f, radius);
			height = std::max(1e-8f, height);
			cornerCount = std::max(3, cornerCount);

			std::vector<MeshResource> faces;
			faces.reserve(2 * cornerCount);
			std::vector<Float4> uvs(4);

			Radians dAlpha(2.0f * math::pi / cornerCount);
			float dist = radius * math::Cos(0.5f * dAlpha);
			float width = 2.0f * radius * math::Sin(0.5f * dAlpha);
			for (int i = 0; i < cornerCount; i++)
			{
				Radians alpha = (i + 0.5f) * dAlpha;

				MeshResource face = Quad();
				face.Scale(Float3(width, height, 1.0f));
				face.Rotate(Float3x3::RotateZ(Radians(math::pi2) + alpha) * Float3x3::rot90x);
				face.Translate(Float3(dist * math::Cos(alpha), dist * math::Sin(alpha), 0.0f));

				uvs[0] = Float4((i + 0.0f) / cornerCount, 0.0f, 0.0f, 0.0f);
				uvs[1] = Float4((i + 0.0f) / cornerCount, 1.0f, 0.0f, 0.0f);
				uvs[2] = Float4((i + 1.0f) / cornerCount, 0.0f, 0.0f, 0.0f);
				uvs[3] = Float4((i + 1.0f) / cornerCount, 1.0f, 0.0f, 0.0f);
				face.ModifyUVs([&uvs](std::span<Float4> faceUvs) { std::copy(uvs.begin(), uvs.end(), faceUvs.begin()); });

				faces.emplace_back(std::move(face));
			}

			return MeshResource::Merge(faces, name, true);
		}
		MeshResource ZylinderSmooth(float radius, float height, int cornerCount, const std::string& name)
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(3);
			meshes.emplace_back(std::move(ZylinderMantleSmooth(radius, height, cornerCount, "zylinderSmooth0")));
			meshes.emplace_back(std::move(Disk(radius, cornerCount, "zylinderSmooth1").Translate(0.5f * height * Float3::up)));
			meshes.emplace_back(std::move(meshes[1].GetCopy("zylinderSmooth2").Rotate(Float3x3::rot180x)));
			return MeshResource::Merge(meshes, name, true);
		}
		MeshResource ZylinderFlat(float radius, float height, int cornerCount, const std::string& name)
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(3);
			meshes.emplace_back(std::move(ZylinderMantleFlat(radius, height, cornerCount, "zylinderFlat0")));
			meshes.emplace_back(std::move(Disk(radius, cornerCount, "zylinderFlat1").Translate(0.5f * height * Float3::up)));
			meshes.emplace_back(std::move(meshes[1].GetCopy("zylinderFlat2").Rotate(Float3x3::rot180x)));
			return MeshResource::Merge(meshes, name, true);
		}

		MeshResource ArrowSmooth(Float3 direction, float bodyHeight, float bodyRadius, float headHeight, float headRadius, int cornerCount, const std::string& name)
		{
			if (direction == Float3(0.0f))
				direction = Float3::up;
			else
				direction = direction.Normalize();

			bodyHeight = std::max(1e-8f, bodyHeight);
			bodyRadius = std::max(1e-8f, bodyRadius);
			headHeight = std::max(1e-8f, headHeight);
			headRadius = std::max(headRadius, bodyRadius);
			cornerCount = std::max(3, cornerCount);

			std::vector<MeshResource> meshes;
			meshes.reserve(4);

			meshes.emplace_back(std::move(Disk(bodyRadius, cornerCount, "arrowSmooth0").Rotate(Float3x3::rot180x)));
			meshes.emplace_back(std::move(ZylinderMantleSmooth(bodyRadius, bodyHeight, cornerCount, "arrowSmooth1").Translate(0.5f * bodyHeight * Float3::up)));
			meshes.emplace_back(std::move(ArcFlatUv(bodyRadius, headRadius, Degrees(360.0f), cornerCount + 1, "arrowSmooth2").Translate(-bodyHeight * Float3::up).Rotate(Float3x3::rot180x)));
			meshes.emplace_back(std::move(ConeMantleSmooth(headRadius, headHeight, cornerCount, "arrowSmooth3").Translate(bodyHeight * Float3::up)));

			Float4x4 rotation = Float4x4::RotateFromTo(Float3::up, direction);
			return MeshResource::Merge(meshes, name, true).Rotate(rotation);
		}
		MeshResource ArrowFlat(Float3 direction, float bodyHeight, float bodyRadius, float headHeight, float headRadius, int cornerCount, const std::string& name)
		{
			if (direction == Float3(0.0f))
				direction = Float3::up;
			else
				direction = direction.Normalize();

			bodyHeight = std::max(1e-8f, bodyHeight);
			bodyRadius = std::max(1e-8f, bodyRadius);
			headHeight = std::max(1e-8f, headHeight);
			headRadius = std::max(headRadius, bodyRadius);
			cornerCount = std::max(3, cornerCount);

			std::vector<MeshResource> meshes;
			meshes.reserve(4);

			meshes.emplace_back(std::move(Disk(bodyRadius, cornerCount, "arrowFlat0").Rotate(Float3x3::rot180x)));
			meshes.emplace_back(std::move(ZylinderMantleFlat(bodyRadius, bodyHeight, cornerCount, "arrowFlat1").Translate(0.5f * bodyHeight * Float3::up)));
			meshes.emplace_back(std::move(ArcFlatUv(bodyRadius, headRadius, Degrees(360.0f), cornerCount + 1, "arrowFlat2").Translate(-bodyHeight * Float3::up).Rotate(Float3x3::rot180x)));
			meshes.emplace_back(std::move(ConeMantleFlat(headRadius, headHeight, cornerCount, "arrowFlat3").Translate(bodyHeight * Float3::up)));

			Float4x4 rotation = Float4x4::RotateFromTo(Float3::up, direction);
			return MeshResource::Merge(meshes, name, true).Rotate(rotation);
		}

		MeshResource ThreeLeg()
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(3);

			meshes.emplace_back(std::move(ArrowFlat(Float3::right, 0.8f, 0.1f, 0.2f, 0.2f, 8, "threeLeg0")));
			meshes.emplace_back(std::move(ArrowFlat(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 8, "threeLeg1")));
			meshes.emplace_back(std::move(ArrowFlat(Float3::up, 0.8f, 0.1f, 0.2f, 0.2f, 8, "threeLeg2")));
			meshes[0].AddColor(Float4::red);
			meshes[1].AddColor(Float4::green);
			meshes[2].AddColor(Float4::blue);

			return MeshResource::Merge(meshes, "threeLeg", true);
		}
		MeshResource FourLeg()
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(4);

			meshes.emplace_back(std::move(ArrowFlat(Float3::right, 0.8f, 0.1f, 0.2f, 0.2f, 8, "fourLeg0")));
			meshes.emplace_back(std::move(ArrowFlat(Float3::forward, 0.8f, 0.1f, 0.2f, 0.2f, 8, "fourLeg1")));
			meshes.emplace_back(std::move(ArrowFlat(Float3::up, 0.8f, 0.1f, 0.2f, 0.2f, 8, "fourLeg2")));
			meshes.emplace_back(std::move(ArrowFlat(Float3::down, 0.8f, 0.1f, 0.2f, 0.2f, 8, "fourLeg3")));
			meshes[0].AddColor(Float4::red);
			meshes[1].AddColor(Float4::green);
			meshes[2].AddColor(Float4::blue);
			meshes[3].AddColor(Float4::white);

			return MeshResource::Merge(meshes, "fourLeg", true);
		}

		MeshResource Camera()
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(2);

			meshes.emplace_back(std::move(ZylinderSmooth(0.1f, 0.05f, 16, "Roll0")));
			meshes[0].Rotate(Float3x3::rot90y).Translate(0.2f * Float3::forward + 0.1f * Float3::down);
			meshes[0].AddColor(Float4::gray);
			meshes.emplace_back(std::move(ZylinderSmooth(0.1f, 0.05f, 16, "Roll1")));
			meshes[1].Rotate(Float3x3::rot90y).Translate(0.2f * Float3::forward + 0.1f * Float3::up);
			meshes[1].AddColor(Float4::gray);
			meshes.emplace_back(std::move(Cube()));
			meshes[2].Scale(Float3(0.15f, 0.2f, 0.5f));
			meshes[2].AddColor(Float4(1.0f, 0.4f, 0.4f));
			meshes.emplace_back(std::move(ConeFlat(0.15f, 0.15f, 4, "CameraHead")));
			meshes[3].Rotate(Float3x3::rot45z).Translate(0.35f * Float3::down);
			meshes[3].AddColor(Float4::gray);

			return MeshResource::Merge(meshes, "camera", true);
		}
		MeshResource Frame(float radius, const Float3& lengths)
		{
			std::vector<MeshResource> meshes;
			meshes.reserve(20);
			float dir0[4] = { 1, -1,  1, -1 };
			float dir1[4] = { 1,  1, -1, -1 };

			for (uint32_t i = 0; i < 4; i++)
			{
				MeshResource mesh = ZylinderMantleFlat(radius / math::sqrt2, lengths.x - radius, 4, "");
				mesh.Rotate(Float4x4::RotateFromTo(Float3::up, Float3(1, 0, 0)) * Float4x4::rot45z);
				mesh.Translate(Float3(0.0f, dir0[i] * 0.5f * lengths.y, dir1[i] * 0.5f * lengths.y));
				meshes.emplace_back(std::move(mesh));
			}
			for (uint32_t i = 0; i < 4; i++)
			{
				MeshResource mesh = ZylinderMantleFlat(radius / math::sqrt2, lengths.y - radius, 4, "");
				mesh.Rotate(Float4x4::RotateFromTo(Float3::up, Float3(0, 1, 0)) * Float4x4::rot45z);
				mesh.Translate(Float3(dir0[i] * 0.5f * lengths.x, 0.0f, dir1[i] * 0.5f * lengths.y));
				meshes.emplace_back(std::move(mesh));
			}
			for (uint32_t i = 0; i < 4; i++)
			{
				MeshResource mesh = ZylinderMantleFlat(radius / math::sqrt2, lengths.z - radius, 4, "");
				mesh.Rotate(Float4x4::RotateFromTo(Float3::up, Float3(0, 0, 1)) * Float4x4::rot45z);
				mesh.Translate(Float3(dir0[i] * 0.5f * lengths.x, dir1[i] * 0.5f * lengths.y, 0.0f));
				meshes.emplace_back(std::move(mesh));
			}

			for (uint32_t i = 0; i < 2; i++)
				for (uint32_t j = 0; j < 2; j++)
					for (uint32_t k = 0; k < 2; k++)
					{
						Float3 sign = Float3((i == 0) ? -1.0f : 1.0f, (j == 0) ? -1.0f : 1.0f, (k == 0) ? -1.0f : 1.0f);
						Float3 pos = 0.5f * sign * Float3(lengths.x, lengths.y, lengths.z);
						MeshResource mesh = Cube();
						mesh.Transform(Float4x4::TRS(pos, Float4x4::identity, radius * Float3::one));
						mesh.RescaleUVs(Float4(2 * radius, 0.5f * radius, 1.0f, 1.0f), Float4::zero);
						meshes.emplace_back(std::move(mesh));
					}

			return MeshResource::Merge(meshes, "frame", true);
		}

        MeshResource EMBER_CORE_API TranslateHandleFrame(float width, float length, Float4 colorX, Float4 colorY, Float4 colorZ)
        {
            std::vector<MeshResource> meshes;
            // Shared half zylinders (2 quads each):
            meshes.emplace_back(MeshGenerator::ClockwiseQuad(
                Float3(0.5f * width, 0.5f * width, 0.5f * width),
                Float3(0.5f * width, 0.5f * width, -0.5f * width),
                Float3(0.5f * width + length, 0.5f * width, -0.5f * width),
                Float3(0.5f * width + length, 0.5f * width, 0.5f * width)));
            meshes.emplace_back(MeshGenerator::ClockwiseQuad(
                Float3(0.5f * width + length, 0.5f * width, -0.5f * width),
                Float3(0.5f * width, 0.5f * width, -0.5f * width),
                Float3(0.5f * width, -0.5f * width, -0.5f * width),
                Float3(0.5f * width + length, -0.5f * width, -0.5f * width)));
            meshes.emplace_back(MeshGenerator::ClockwiseQuad(
                Float3(0.5f * width, 0.5f * width, 0.5f * width),
                Float3(0.5f * width, 0.5f * width + length, 0.5f * width),
                Float3(0.5f * width, 0.5f * width + length, -0.5f * width),
                Float3(0.5f * width, 0.5f * width, -0.5f * width)));
            meshes.emplace_back(MeshGenerator::ClockwiseQuad(
                Float3(0.5f * width, 0.5f * width, -0.5f * width),
                Float3(0.5f * width, 0.5f * width + length, -0.5f * width),
                Float3(-0.5f * width, 0.5f * width + length, -0.5f * width),
                Float3(-0.5f * width, 0.5f * width, -0.5f * width)));

            // None-shared zylinders:
            {
                MeshResource zylinder = MeshGenerator::ZylinderMantleFlat(math::sqrt2Inv * width, length, 4);
				Float4x4 rotation = Float4x4::RotateX(Radians(math::pi2)) * Float4x4::RotateZ(Radians(math::pi4));
                zylinder.Rotate(rotation);
                zylinder.Translate(Float3(width + length, 0.5f * (width + length), 0.0f));
                meshes.emplace_back(std::move(zylinder));
            }
            {
                MeshResource zylinder = MeshGenerator::ZylinderMantleFlat(math::sqrt2Inv * width, length, 4);
				Float4x4 rotation = Float4x4::RotateZ(Radians(math::pi2)) * Float4x4::RotateX(Radians(math::pi2)) * Float4x4::RotateZ(Radians(math::pi4));
                zylinder.Rotate(rotation);
                zylinder.Translate(Float3(0.5f * (width + length), width + length, 0.0f));
                meshes.emplace_back(std::move(zylinder));
            }

            // Fill open corners cubes with quads:
            meshes.emplace_back(Quad().Scale(width).Translate(Float3(width + length, width + length, 0.5f * width)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateX(Radians(math::pi))).Translate(Float3(width + length, width + length, -0.5f * width)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateY(Radians(math::pi2))).Translate(Float3(1.5f * width + length, width + length, 0.0f)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateX(Radians(-math::pi2))).Translate(Float3(width + length, 1.5f * width + length, 0.0f)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateX(Radians(math::pi))).Translate(Float3(0.0f, 0.0f, -0.5f * width)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateX(Radians(math::pi))).Translate(Float3(width + length, 0.0f, -0.5f * width)));
			meshes.emplace_back(Quad().Scale(width).Rotate(Float4x4::RotateX(Radians(math::pi))).Translate(Float3(0.0f, width + length, -0.5f * width)));
            meshes.emplace_back(MeshGenerator::Triangle(Float3(1.5f * width + length, -0.5f * width, -0.5f * width), Float3(1.5f * width + length, 0.5f * width, -0.5f * width), Float3(1.5f * width + length, 0.5f * width, 0.5f * width)));
            meshes.emplace_back(MeshGenerator::Triangle(Float3(-0.5f * width, 1.5f * width + length, -0.5f * width), Float3(0.5f * width, 1.5f * width + length, 0.5f * width), Float3(0.5f * width, 1.5f * width + length, -0.5f * width)));

            // Merge all meshes together and copy+rotate the entire thing twice:
			std::vector<MeshResource> meshes2;
            meshes2.emplace_back(MeshResource::Merge(meshes, "", true));
			meshes2.emplace_back(meshes2[0].GetCopy().Rotate(Float4x4::Rotate(Float3::one.Normalize(), Radians(2.0f * math::pi / 3.0f))));
			meshes2.emplace_back(meshes2[0].GetCopy().Rotate(Float4x4::Rotate(Float3::one.Normalize(), Radians(4.0f * math::pi / 3.0f))).GetCopy());
            // Give each copy its own color:
            meshes2[0].AddColor(colorZ);    // orthogonal to z.
            meshes2[1].AddColor(colorX);    // orthogonal to x.
            meshes2[2].AddColor(colorY);    // orthogonal to y.
			return MeshResource::Merge(meshes2, "translateHandleFrame", true);
        }
	}
}