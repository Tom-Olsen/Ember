#pragma once
#include "emberMath.h"
#include "iHandleTarget.h"
#include "mesh.h"
#include <cstdint>



namespace emberEditor
{
	class RotateHandle
	{
	public: // Enums:
		enum class SubHandle
		{
			none,
			axisX,
			axisY,
			axisZ
		};

	private: // Members:
        float m_handleScale;
		CoordinateSpace m_coordinateSpace;
		IHandleTarget* m_pHandleTarget;
        // Geometry:
		static float s_arcStart;
		static float s_arcEnd;
		static float s_arcWidth;
		static float s_arcCornerCount;
		// Interaction:
		static Degrees s_rotationSensitivity;

		// State:
		bool m_isDragging;
		SubHandle m_hoveredSubHandle;
		SubHandle m_activeSubHandle;
		Float3x3 m_dragStartRotation;
		Degrees m_dragStartAngle;
		Float2 m_dragStartMousePos;
		Float3 m_dragAxisDir;
		uint32_t m_octantIndex;

		// Meshes:
		emberCore::MeshResource m_arcMesh;

	public: // Methods:
		// Constructor/Destructor:
		RotateHandle();
		~RotateHandle();

		// Target:
		void SetTarget(IHandleTarget* pHandleTarget);
		void ClearTarget();
		bool HasTarget() const;

		// Coordinate space:
		void SetCoordinateSpace(CoordinateSpace coordinateSpace);
		CoordinateSpace GetCoordinateSpace() const;

		// Handle:
		SubHandle GetHoveredSubHandle() const;
		SubHandle GetActiveSubHandle() const;
		bool GetIsDragging() const;

		// Update/Draw:
		void Update();
		void Draw();

	private: // Methods:
		void ResetInteractionState();
		void CreateMeshes();
		void TryBeginDrag();
		void UpdateDrag();
		void UpdateOctant();
		void UpdateHoveredSubHandle();
		
		// Helpers:
		float Size() const;
		float SizeAtPosition(const Float3& position) const;
		Float4x4 HandleRotationMatrix() const;
		Float4x4 LocalToWorldMatrix();
		Float4 SubHandleStateColor(RotateHandle::SubHandle subHandle);
		void TryPickAxisSubHandle(RotateHandle::SubHandle subHandle, const Float4x4& localToWorldMatrix, const Ray& ray, float& closestHitDistanceSq);

        // Static helpers:
		static Degrees RotationAngle(const Float3x3& rotation, const Float3& axisDir, SubHandle subHandle);
		static Float3 SubHandleDirection(RotateHandle::SubHandle subHandle);
		static Float4 SubHandleBaseColor(RotateHandle::SubHandle subHandle);
		static Float3 OctantSigns(uint32_t octantIndex);
		static Float4x4 OctantMatrix(RotateHandle::SubHandle subHandle, uint32_t octantIndex);
        static float OctantRotationSign(uint32_t octantIndex, RotateHandle::SubHandle subHandle);
	};
}