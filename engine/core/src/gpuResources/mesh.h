#pragma once
#include "commonAssetId.h"
#include "commonMeshGeometry.h"
#include "commonSubmesh.h"
#include "emberCoreExport.h"
#include "emberMath.h"
#include "resourceHandle.h"
#include "resourceRegistry.h"
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>



// Forward declarations:
namespace emberBackendInterface
{
	class IMesh;
}


//// Set zero values if vectors not set:
//if (m_normals.size() != GetVertexCount())
//	m_normals.resize(GetVertexCount(), Float3::up);
//if (m_tangents.size() != GetVertexCount())
//	m_tangents.resize(GetVertexCount(), Float3::right);
//if (m_colors.size() != GetVertexCount())
//	m_colors.resize(GetVertexCount(), Float4::white);
//if (m_uvs.size() != GetVertexCount())
//	m_uvs.resize(GetVertexCount(), Float4::zero);

namespace emberCore
{
	// Forward declarations:
	class AssetLibrary;
	class MeshResource;
	using Mesh = ResourceHandle<MeshResource>;



	class EMBER_CORE_API MeshResource
	{
		// Friends:
		friend class AssetLibrary;
		friend class Renderer;

	public: // Types:
		using ResourceFamily = MeshResource;

	private: // Members:
		AssetLibrary* m_pAssetLibrary = nullptr;	// owning library or nullptr, stays with the library slot on move
		emberCommon::AssetId m_assetId;				// assigned by the owning library, stays with the library slot on move
		std::string m_name;
		std::vector<Float3> m_positions;
		std::vector<Float3> m_normals;
		std::vector<Float3> m_tangents;
		std::vector<Float4> m_colors;
		std::vector<Float4> m_uvs;
		std::vector<Uint3> m_triangles;
		std::vector<emberCommon::Submesh> m_submeshes = { emberCommon::Submesh() };
        Bounds m_bounds;
		std::unique_ptr<emberBackendInterface::IMesh> m_pIMesh;
		ResourceRegistry<MeshResource>::Lifetime m_lifetime;

	public: // Methods:
		// Constructors/Destructor:
		MeshResource();
		MeshResource(const std::string& name);
		MeshResource(emberBackendInterface::IMesh* pIMesh);
		~MeshResource();

		// Non-copyable:
		MeshResource(const MeshResource&) = delete;
		MeshResource& operator=(const MeshResource&) = delete;

		// Movable:
		MeshResource(MeshResource&& other) noexcept;
		MeshResource& operator=(MeshResource&& other);

		// Setters:
		void SetName(const std::string& name);	// library owned meshes keep the old name if the new one is empty or taken

		// Geometry: (validates and replaces entire mesh data)
		void SetGeometry(const emberCommon::MeshGeometry& geometry);
		void MoveGeometry(emberCommon::MeshGeometry&& geometry);

		// Optional vertex attributes: (added attributes must match the vertex count, adding an existing attribute is ignored)
		void AddNormals(const std::vector<Float3>& normals);
		void AddTangents(const std::vector<Float3>& tangents);
		void AddColors(const std::vector<Float4>& colors);
		void AddColor(const Float4& color);
		void AddUVs(const std::vector<Float4>& uvs);
		void RemoveNormals();
		void RemoveTangents();
		void RemoveColors();
		void RemoveUVs();

		// In-place vertex attribute edits: (changes are uploaded after the modifier returns)
		void ModifyPositions(const std::function<void(std::span<Float3>)>& modifier);
		void ModifyNormals(const std::function<void(std::span<Float3>)>& modifier);
		void ModifyTangents(const std::function<void(std::span<Float3>)>& modifier);
		void ModifyColors(const std::function<void(std::span<Float4>)>& modifier);
		void ModifyUVs(const std::function<void(std::span<Float4>)>& modifier);

		// Getters:
		Mesh GetHandle() &;	// only callable by l-value meshes.
		const emberCommon::AssetId& GetAssetId() const;	// invalid if the mesh is not owned by an AssetLibrary
		const std::string& GetName() const;
		bool IsEmpty() const;
		uint32_t GetVertexCount() const;
		uint32_t GetTriangleCount() const;
		uint32_t GetSubmeshCount() const;
		const std::vector<Float3>& GetPositions() const;
		const std::vector<Float3>& GetNormals() const;
		const std::vector<Float3>& GetTangents() const;
		const std::vector<Float4>& GetColors() const;
		const std::vector<Float4>& GetUVs() const;
		const std::vector<Uint3>& GetTriangles() const;
		const emberCommon::Submesh& GetSubmesh(uint32_t submeshIndex) const;
		const std::vector<emberCommon::Submesh>& GetSubmeshes() const;
		emberCommon::MeshGeometry GetGeometry() const;
        Bounds GetBounds() const;
		RayMeshHit IntersectRay(const Ray& localRay) const;
		MeshResource GetCopy(const std::string& newName = "") const;

		// Mesh transformations (changes *this):
		MeshResource& Translate(const Float3& translation) &;
		MeshResource  Translate(const Float3& translation) &&;
		MeshResource& Rotate(const Float3x3& rotation) &;
		MeshResource  Rotate(const Float3x3& rotation) &&;
		MeshResource& Rotate(const Float4x4& rotation) &;
		MeshResource  Rotate(const Float4x4& rotation) &&;
		MeshResource& Scale(const Float3& scale) &;
		MeshResource  Scale(const Float3& scale) &&;
		MeshResource& Scale(float scale) &;
		MeshResource  Scale(float scale) &&;
		MeshResource& Transform(const Float4x4& transformationMatrix) &;
		MeshResource  Transform(const Float4x4& transformationMatrix) &&;
		MeshResource& Subdivide() &;
		MeshResource  Subdivide() &&;
		MeshResource& Spherify(float factor, float radius) &;
		MeshResource  Spherify(float factor, float radius) &&;
		MeshResource& InvertFaces() &;
		MeshResource  InvertFaces() &&;
		MeshResource& RescaleUVs(const Float4& scale, const Float4& offset) &;
		MeshResource  RescaleUVs(const Float4& scale, const Float4& offset) &&;
		MeshResource& Mirror(const Float3& planePosition, const Float3& planeNormal) &;
		MeshResource  Mirror(const Float3& planePosition, const Float3& planeNormal) &&;
		void ComputeNormals();
		void ComputeTangents();

		// Mesh operations:
		// Submeshes are preserved in order unless mergeSubmeshes is true, which combines them into one range covering the entire mesh.
		static MeshResource Merge(const std::vector<MeshResource>& meshes, const std::string& name = "", bool mergeSubmeshes = false);

	private: // Methods:
		// Movable:
		void Move(MeshResource&& other) noexcept;

		// Backend access:
		emberBackendInterface::IMesh* const GetInterfaceHandle() const;
		
		// Naming:
		void ApplyName(const std::string& name);
		
		// Validation:
		static void ValidateGeometry(const emberCommon::MeshGeometry& geometry);
		static void ValidateAttributeCount(size_t attributeCount, size_t vertexCount, const std::string& attributeName);
		
		// GPU upload/Bounds:
		void RegisterUpdate();
		void UpdateBounds();
		
		// Mesh modifiers:
		void ApplyTranslate(const Float3& translation);
		void ApplyRotate(const Float3x3& rotation);
		void ApplyRotate(const Float4x4& rotation);
		void ApplyScale(const Float3& scale);
		void ApplyScale(float scale);
		void ApplyTransform(const Float4x4& transformationMatrix);
		void ApplySubdivide();
		void ApplySpherify(float factor, float radius);
		void ApplyInvertFaces();
		void ApplyRescaleUVs(const Float4& scale, const Float4& offset);
		void ApplyMirror(const Float3& planePosition, const Float3& planeNormal);
	};
}