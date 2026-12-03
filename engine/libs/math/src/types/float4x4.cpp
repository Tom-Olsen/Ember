#include "float4x4.h"
#include "float3.h"
#include "float3x3.h"
#include "float4.h"
#include "geometry3d.h"
#include "mathFunctions.h"
#include "uint3.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <optional>
#include <ostream>
#include <stdexcept>



namespace emberMath
{
	// Public Methods:
	// Constructors:
	Float4x4::Float4x4(const float* const array)
	{
		for (uint32_t i = 0; i < 16; i++)
			data[i] = array[i];
	}
	Float4x4::Float4x4(const Float3x3& other)
	{
		data[0] = other.data[0]; data[4] = other.data[3]; data[ 8] = other.data[6]; data[12] = 0.0f;
		data[1] = other.data[1]; data[5] = other.data[4]; data[ 9] = other.data[7]; data[13] = 0.0f;
		data[2] = other.data[2]; data[6] = other.data[5]; data[10] = other.data[8]; data[14] = 0.0f;
		data[3] = 0.0f; data[7] = 0.0f; data[11] = 0.0f; data[15] = 1.0f;
	}
	Float4x4::Float4x4(const Float4x4& other)
	{
		for (uint32_t i = 0; i < 16; i++)
			data[i] = other.data[i];
	}



	// Static constructors:
	Float4x4 Float4x4::Rows(const Float4& row0, const Float4& row1, const Float4& row2, const Float4& row3)
	{
		return Float4x4
		(row0.x, row1.x, row2.x, row3.x,
		 row0.y, row1.y, row2.y, row3.y,
		 row0.z, row1.z, row2.z, row3.z,
		 row0.w, row1.w, row2.w, row3.w);
	}
	Float4x4 Float4x4::Rows
	(float row0x, float row0y, float row0z, float row0w,
	 float row1x, float row1y, float row1z, float row1w,
	 float row2x, float row2y, float row2z, float row2w,
	 float row3x, float row3y, float row3z, float row3w)
	{
		return Float4x4
		(row0x, row1x, row2x, row3x,
		 row0y, row1y, row2y, row3y,
		 row0z, row1z, row2z, row3z,
		 row0w, row1w, row2w, row3w);
	}
	Float4x4 Float4x4::Columns(const Float4& column0, const Float4& column1, const Float4& column2, const Float4& column3)
	{
		return Float4x4
		(column0.x, column0.y, column0.z, column0.w,
		 column1.x, column1.y, column1.z, column1.w,
		 column2.x, column2.y, column2.z, column2.w,
		 column3.x, column3.y, column3.z, column3.w);
	}
	Float4x4 Float4x4::Columns
	(float column0x, float column0y, float column0z, float column0w,
	 float column1x, float column1y, float column1z, float column1w,
	 float column2x, float column2y, float column2z, float column2w,
	 float column3x, float column3y, float column3z, float column3w)
	{
		return Float4x4
		(column0x, column0y, column0z, column0w,
		 column1x, column1y, column1z, column1w,
		 column2x, column2y, column2z, column2w,
		 column3x, column3y, column3z, column3w);
	}



	// Math operations:
	Float4x4 Float4x4::Transpose() const
	{
		return Float4x4
		(data[0], data[4], data[8], data[12],
		 data[1], data[5], data[9], data[13],
		 data[2], data[6], data[10], data[14],
		 data[3], data[7], data[11], data[15]);
	}
	float Float4x4::Determinant() const
	{
		return data[0] * (data[5] * (data[10] * data[15] - data[11] * data[14]) - data[6] * (data[9] * data[15] - data[11] * data[13]) + data[7] * (data[9] * data[14] - data[10] * data[13]))
			 - data[1] * (data[4] * (data[10] * data[15] - data[11] * data[14]) - data[6] * (data[8] * data[15] - data[11] * data[12]) + data[7] * (data[8] * data[14] - data[10] * data[12]))
			 + data[2] * (data[4] * (data[9] * data[15] - data[11] * data[13]) - data[5] * (data[8] * data[15] - data[11] * data[12]) + data[7] * (data[8] * data[13] - data[9] * data[12]))
			 - data[3] * (data[4] * (data[9] * data[14] - data[10] * data[13]) - data[5] * (data[8] * data[14] - data[10] * data[12]) + data[6] * (data[8] * data[13] - data[9] * data[12]));
	}
	Float4x4 Float4x4::Inverse() const
	{
		float det = Determinant();
		return Inverse(det);
	}
	Float4x4 Float4x4::Inverse(float det) const
	{
		if (det == 0.0f)
			return Float4x4::zero;
		float invDet = 1.0f / det;
		return Float4x4::Columns
		(// column 0:
			(data[5] * (data[10] * data[15] - data[11] * data[14]) - data[6] * (data[9] * data[15] - data[11] * data[13]) + data[7] * (data[9] * data[14] - data[10] * data[13])) * invDet,
			-(data[1] * (data[10] * data[15] - data[11] * data[14]) - data[2] * (data[9] * data[15] - data[11] * data[13]) + data[3] * (data[9] * data[14] - data[10] * data[13])) * invDet,
			(data[1] * (data[6] * data[15] - data[7] * data[14]) - data[2] * (data[5] * data[15] - data[7] * data[13]) + data[3] * (data[5] * data[14] - data[6] * data[13])) * invDet,
			-(data[1] * (data[6] * data[11] - data[7] * data[10]) - data[2] * (data[5] * data[11] - data[7] * data[9]) + data[3] * (data[5] * data[10] - data[6] * data[9])) * invDet,
			// column 1:
			-(data[4] * (data[10] * data[15] - data[11] * data[14]) - data[6] * (data[8] * data[15] - data[11] * data[12]) + data[7] * (data[8] * data[14] - data[10] * data[12])) * invDet,
			(data[0] * (data[10] * data[15] - data[11] * data[14]) - data[2] * (data[8] * data[15] - data[11] * data[12]) + data[3] * (data[8] * data[14] - data[10] * data[12])) * invDet,
			-(data[0] * (data[6] * data[15] - data[7] * data[14]) - data[2] * (data[4] * data[15] - data[7] * data[12]) + data[3] * (data[4] * data[14] - data[6] * data[12])) * invDet,
			(data[0] * (data[6] * data[11] - data[7] * data[10]) - data[2] * (data[4] * data[11] - data[7] * data[8]) + data[3] * (data[4] * data[10] - data[6] * data[8])) * invDet,
			// column 2:
			(data[4] * (data[9] * data[15] - data[11] * data[13]) - data[5] * (data[8] * data[15] - data[11] * data[12]) + data[7] * (data[8] * data[13] - data[9] * data[12])) * invDet,
			-(data[0] * (data[9] * data[15] - data[11] * data[13]) - data[1] * (data[8] * data[15] - data[11] * data[12]) + data[3] * (data[8] * data[13] - data[9] * data[12])) * invDet,
			(data[0] * (data[5] * data[15] - data[7] * data[13]) - data[1] * (data[4] * data[15] - data[7] * data[12]) + data[3] * (data[4] * data[13] - data[5] * data[12])) * invDet,
			-(data[0] * (data[5] * data[11] - data[7] * data[9]) - data[1] * (data[4] * data[11] - data[7] * data[8]) + data[3] * (data[4] * data[9] - data[5] * data[8])) * invDet,
			// column 3:
			-(data[4] * (data[9] * data[14] - data[10] * data[13]) - data[5] * (data[8] * data[14] - data[10] * data[12]) + data[6] * (data[8] * data[13] - data[9] * data[12])) * invDet,
			(data[0] * (data[9] * data[14] - data[10] * data[13]) - data[1] * (data[8] * data[14] - data[10] * data[12]) + data[2] * (data[8] * data[13] - data[9] * data[12])) * invDet,
			-(data[0] * (data[5] * data[14] - data[6] * data[13]) - data[1] * (data[4] * data[14] - data[6] * data[12]) + data[2] * (data[4] * data[13] - data[5] * data[12])) * invDet,
			(data[0] * (data[5] * data[10] - data[6] * data[9]) - data[1] * (data[4] * data[10] - data[6] * data[8]) + data[2] * (data[4] * data[9] - data[5] * data[8])) * invDet
		);
	}
	bool Float4x4::IsEpsilonZero(float absEpsilon) const
	{
        assert(absEpsilon > 0.0f);
		for (uint32_t i = 0; i < 16; i++)
			if (!math::IsEpsilonZero(data[i], absEpsilon))
				return false;
		return true;
	}
	bool Float4x4::IsAffine(float absEpsilon) const
	{
		// All entries finite:
		for (float value : data)
		{
			if (!math::IsFinite(value))
				return false;
		}
		// Last row ~(0, 0, 0, 1):
		return math::IsEpsilonZero(data[3], absEpsilon)
			&& math::IsEpsilonZero(data[7], absEpsilon)
			&& math::IsEpsilonZero(data[11], absEpsilon)
			&& math::IsEpsilonZero(data[15] - 1.0f, absEpsilon);
	}
	bool Float4x4::HasSkew(float absEpsilon) const
	{
		if (!IsAffine(absEpsilon))
			return false;

		// In the absence of skew, every pair of nonzero linear columns is orthogonal.
		const Float3 columns[3] = {GetScaledLinearColumn(0), GetScaledLinearColumn(1), GetScaledLinearColumn(2)};
		const float lengths[3] = {columns[0].Length(), columns[1].Length(), columns[2].Length()};
		for (uint32_t i = 0; i < 2; i++)
		{
			for (uint32_t j = i + 1; j < 3; j++)
			{
				const float dot = Float3::Dot(columns[i], columns[j]);
				if (math::Abs(dot) > absEpsilon * lengths[i] * lengths[j])
					return true;
			}
		}
		return false;
	}
	// Factors the upper-left 3x3 into a proper rotation and an upper triangular stretch.
	void Float4x4::DecomposeLinear(Float3x3& rotation, Float3x3& upper) const
	{
		const Float3x3 linear(*this);
		const Float3 columns[3] = {linear.GetColumn(0), linear.GetColumn(1), linear.GetColumn(2)};

		// Factor nonzero columns first so a zero scale axis cannot consume a needed basis vector.
		uint32_t order[3];
		uint32_t count = 0;
		for (uint32_t column = 0; column < 3; column++)
			if (columns[column] != Float3::zero)
				order[count++] = column;
		if (count == 3)
		{
			linear.DecomposeQR(rotation, upper);
			return;
		}
		for (uint32_t column = 0; column < 3; column++)
			if (columns[column] == Float3::zero)
				order[count++] = column;

		Float3x3 orderedRotation;
		Float3x3 orderedUpper;
		Float3x3::Columns(columns[order[0]], columns[order[1]], columns[order[2]]).DecomposeQR(orderedRotation, orderedUpper);
		for (uint32_t row = 0; row < 3; row++)
		{
			for (uint32_t column = 0; column < 3; column++)
			{
				rotation[{row, order[column]}] = orderedRotation[{row, column}];
				upper[{order[row], order[column]}] = orderedUpper[{row, column}];
			}
		}

		// A reordered zero axis can restore the rotation's handedness without changing the product.
		if (rotation.Determinant() < 0.0f)
		{
			for (uint32_t row = 0; row < 3; row++)
				rotation[{row, order[2]}] = -rotation[{row, order[2]}];
		}
	}
	bool Float4x4::DecomposeTRKS(Float3& translation, Float3x3& rotation, Float3& skew, Float3& scale) const
	{
		if (!IsAffine() || !HasIndependentLinearColumns())
			return false;

		Float3x3 basis;
		Float3x3 upper;
		DecomposeLinear(basis, upper);
		const Float3 diagonal(upper[{0, 0}], upper[{1, 1}], upper[{2, 2}]);
		// A zero pivot can only represent a source column that is already zero.
		for (int column = 0; column < 3; column++)
			if (!math::IsFinite(diagonal[column]) || (diagonal[column] == 0.0f && Float3(GetColumn(column)) != Float3::zero))
				return false;

		const Float3 coefficients
		(
			diagonal.y == 0.0f ? 0.0f : upper[{0, 1}] / diagonal.y,
			diagonal.z == 0.0f ? 0.0f : upper[{0, 2}] / diagonal.z,
			diagonal.z == 0.0f ? 0.0f : upper[{1, 2}] / diagonal.z
		);
		if (!math::IsFinite(coefficients.x) || !math::IsFinite(coefficients.y) || !math::IsFinite(coefficients.z))
			return false;

		translation = GetTranslation();
		rotation = basis;
		skew = coefficients;
		scale = diagonal;
		return true;
	}
	bool Float4x4::DecomposeTRKS(Float3& translation, Float4x4& rotation, Float3& skew, Float3& scale) const
	{
		Float3x3 basis;
		if (!DecomposeTRKS(translation, basis, skew, scale))
			return false;
		rotation = Float4x4(basis);
		return true;
	}



	// Static math operations:
	Float4x4 Float4x4::RotateX(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float4x4::Rows
		(1.0f, 0.0f, 0.0f, 0.0f,
		 0.0f, c, -s, 0.0f,
		 0.0f, s, c, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::RotateY(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float4x4::Rows
		(c, 0.0f, s, 0.0f,
		 0.0f, 1.0f, 0.0f, 0.0f,
		 -s, 0.0f, c, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::RotateZ(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float4x4::Rows
		(c, -s, 0.0f, 0.0f,
		 s, c, 0.0f, 0.0f,
		 0.0f, 0.0f, 1.0f, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::Rotate(const Float3& axis, Radians angle)
	{
        assert(!axis.IsEpsilonZero());

		float c = math::Cos(angle);
		float s = math::Sin(angle);
		float t = 1.0f - c;
		Float3 normalizedAxis = axis.Normalize();
		float x = normalizedAxis.x;
		float y = normalizedAxis.y;
		float z = normalizedAxis.z;
		return Float4x4::Rows
		(x * x * t + c, x * y * t - z * s, x * z * t + y * s, 0.0f,
		 y * x * t + z * s, y * y * t + c, y * z * t - x * s, 0.0f,
		 z * x * t - y * s, z * y * t + x * s, z * z * t + c, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::Rotate(const EulerRadians& angles, const Uint3& rotationOrder, CoordinateSpace space)
	{
		Float4x4 rot[3] = { RotateX(angles.GetX()), RotateY(angles.GetY()), RotateZ(angles.GetZ()) };
		if (space == CoordinateSpace::local)
			return rot[rotationOrder.x] * rot[rotationOrder.y] * rot[rotationOrder.z];
		else if (space == CoordinateSpace::world)
			return rot[rotationOrder.z] * rot[rotationOrder.y] * rot[rotationOrder.x];
		return identity;
	}
	Float4x4 Float4x4::RotateFromTo(const Float3& from, const Float3& to)
	{
        assert(!from.IsEpsilonZero());
        assert(!to.IsEpsilonZero());

		Float3 f = from.Normalize();
		Float3 t = to.Normalize();
		if (f.IsEpsilonEqual(t))
			return Float4x4::identity;
		if (f.IsEpsilonEqual(-t))
		{
			std::optional<Float3> orthogonal = geometry3d::GetOrhtogonalVector(f);
			if (orthogonal.has_value())
			    return Float4x4::Rotate(orthogonal.value(), Radians(math::pi));
            else
                return Float4x4::identity;
		}
		Float3 axis = Float3::Cross(from, to); // normalization not needed, as Rotate(...) will normalize it
		Radians angle = Float3::Angle(from, to);
		return Rotate(axis, angle);
	}
	Float4x4 Float4x4::RotateThreeLeg(const Float3& direction0Old, const Float3& direction0New, const Float3& direction1Old, const Float3& direction1New)
	{
        assert(!direction0Old.IsEpsilonZero());
        assert(!direction0New.IsEpsilonZero());
        assert(!direction1Old.IsEpsilonZero());
        assert(!direction1New.IsEpsilonZero());

		// Rotate direction0Old to direction0New:
		Float3 axis = Float3::Cross(direction0Old, direction0New);
		Radians angle0 = Float3::Angle(direction0Old, direction0New);
		Float3x3 rot0 = Float3x3::Rotate(axis, angle0);

		// Compute missalignment angle between direction1New and direction1Old rotated by rot0:
		Float3 otherOldRotated = rot0 * direction1Old;
		Float3 planeNormal = Float3::Cross(direction1New, direction0New);
		std::optional<Float3> projection = geometry3d::PointToPlaneProjection(otherOldRotated, Float3::zero, planeNormal);
        Radians angle1;
		if (projection.has_value())
        {
            float sign = math::Sign(Float3::Dot(Float3::Cross(otherOldRotated, projection.value()), direction0New));
            angle1 = sign * Float3::Angle(otherOldRotated, projection.value());
        }
        else
            return Float4x4::identity;
		if (Float3::Dot(direction1New, otherOldRotated) < 0)
			angle1 += Radians(math::pi);

		// Rotate by angle around direction0New:
		Float3x3 rot1 = Float3x3::Rotate(direction0New, angle1);

		// Combine rotations:
		return Float4x4(rot1 * rot0);
	}
	Float4x4 Float4x4::Translate(const Float3& translation)
	{
		return Float4x4::Rows
		(1.0f, 0.0f, 0.0f, translation.x,
		 0.0f, 1.0f, 0.0f, translation.y,
		 0.0f, 0.0f, 1.0f, translation.z,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::Scale(const Float3& scale)
	{
		return Float4x4::Rows
		(scale.x, 0.0f, 0.0f, 0.0f,
		 0.0f, scale.y, 0.0f, 0.0f,
		 0.0f, 0.0f, scale.z, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}
	Float4x4 Float4x4::Scale(float scale)
	{
		return Scale(Float3(scale));
	}
	Float4x4 Float4x4::Skew(const Float3& skew)
	{
		return KS(skew, Float3::one);
	}
	Float4x4 Float4x4::KS(const Float3& skew, const Float3& scale)
	{
		const Float3 offDiagonal(skew.x * scale.y, skew.y * scale.z, skew.z * scale.z);
		return Float4x4(Float3x3::UpperTriangular(scale, offDiagonal));
	}
	Float4x4 Float4x4::KS(const Float3& skew, float scale)
	{
		return KS(skew, Float3(scale));
	}
	Float4x4 Float4x4::TR(const Float3& position, const Float3x3& rotationMatrix)
	{
		Float4x4 T = Translate(position);
		return T * Float4x4(rotationMatrix);
	}
	Float4x4 Float4x4::TR(const Float3& position, const Float4x4& rotationMatrix)
	{
		Float4x4 T = Translate(position);
		return T * rotationMatrix;
	}
	Float4x4 Float4x4::TS(const Float3& position, const Float3& scale)
	{
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * S;
	}
	Float4x4 Float4x4::TS(const Float3& position, float scale)
    {
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * S;
    }
	Float4x4 Float4x4::RS(const Float3x3& rotationMatrix, const Float3& scale)
	{
		Float4x4 S = Scale(scale);
		return Float4x4(rotationMatrix) * S;
	}
	Float4x4 Float4x4::RS(const Float3x3& rotationMatrix, float scale)
    {
		Float4x4 S = Scale(scale);
		return Float4x4(rotationMatrix) * S;
    }
	Float4x4 Float4x4::RS(const Float4x4& rotationMatrix, const Float3& scale)
	{
		Float4x4 S = Scale(scale);
		return rotationMatrix * S;
	}
	Float4x4 Float4x4::RS(const Float4x4& rotationMatrix, float scale)
    {
		Float4x4 S = Scale(scale);
		return rotationMatrix * S;
    }
	Float4x4 Float4x4::RKS(const Float3x3& rotationMatrix, const Float3& skew, const Float3& scale)
	{
		return RKS(Float4x4(rotationMatrix), skew, scale);
	}
	Float4x4 Float4x4::RKS(const Float3x3& rotationMatrix, const Float3& skew, float scale)
	{
		return RKS(rotationMatrix, skew, Float3(scale));
	}
	Float4x4 Float4x4::RKS(const Float4x4& rotationMatrix, const Float3& skew, const Float3& scale)
	{
		return rotationMatrix * KS(skew, scale);
	}
	Float4x4 Float4x4::RKS(const Float4x4& rotationMatrix, const Float3& skew, float scale)
	{
		return RKS(rotationMatrix, skew, Float3(scale));
	}
	Float4x4 Float4x4::TRS(const Float3& position, const Float3x3& rotationMatrix, const Float3& scale)
	{
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * Float4x4(rotationMatrix) * S;
	}
    Float4x4 Float4x4::TRS(const Float3& position, const Float3x3& rotationMatrix, float scale)
    {
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * Float4x4(rotationMatrix) * S;
    }
	Float4x4 Float4x4::TRS(const Float3& position, const Float4x4& rotationMatrix, const Float3& scale)
	{
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * rotationMatrix * S;
	}
    Float4x4 Float4x4::TRS(const Float3& position, const Float4x4& rotationMatrix, float scale)
    {
		Float4x4 T = Translate(position);
		Float4x4 S = Scale(scale);
		return T * rotationMatrix * S;
    }
	Float4x4 Float4x4::TRKS(const Float3& position, const Float3x3& rotationMatrix, const Float3& skew, const Float3& scale)
	{
		return TRKS(position, Float4x4(rotationMatrix), skew, scale);
	}
	Float4x4 Float4x4::TRKS(const Float3& position, const Float3x3& rotationMatrix, const Float3& skew, float scale)
	{
		return TRKS(position, rotationMatrix, skew, Float3(scale));
	}
	Float4x4 Float4x4::TRKS(const Float3& position, const Float4x4& rotationMatrix, const Float3& skew, const Float3& scale)
	{
		return Translate(position) * RKS(rotationMatrix, skew, scale);
	}
	Float4x4 Float4x4::TRKS(const Float3& position, const Float4x4& rotationMatrix, const Float3& skew, float scale)
	{
		return TRKS(position, rotationMatrix, skew, Float3(scale));
	}
	Float4x4 Float4x4::Perspective(Radians fov, float aspectRatio, float nearClip, float farClip)
	{
        assert(fov > Radians(0.0f));
        assert(aspectRatio > 0.0f);
        assert(nearClip < farClip);

		//// OpenGL:
		//float tanHalfFov = math::Tan(0.5f * fov);
		//float xx = 1.0f / (aspectRatio * tanHalfFov);
		//float yy = -1.0f / tanHalfFov;
		//float zz = (nearClip + farClip) / (nearClip - farClip);
		//float zw = 2.0f * nearClip * farClip / (nearClip - farClip);
		//
		//return Float4x4::Rows
		//(xx,   0.0f,  0.0f, 0.0f,
		// 0.0f,   yy,  0.0f, 0.0f,
		// 0.0f, 0.0f,    zz,   zw,
		// 0.0f, 0.0f, -1.0f, 0.0f);

		// Vulkan:
		float tanHalfFov = math::Tan(0.5f * fov);
		float xx = 1.0f / (aspectRatio * tanHalfFov);
		float yy = -1.0f / tanHalfFov;
		float zz = -farClip / (farClip - nearClip);
		float zw = -farClip * nearClip / (farClip - nearClip);

		return Float4x4::Rows
		(xx, 0.0f, 0.0f, 0.0f,
		 0.0f, yy, 0.0f, 0.0f,
		 0.0f, 0.0f, zz, zw,
		 0.0f, 0.0f, -1.0f, 0.0f);
	}
	Float4x4 Float4x4::Orthographic(float left, float right, float bottom, float top, float nearClip, float farClip)
	{
        assert(left < right);
        assert(bottom < top);
        assert(nearClip < farClip);

		//// OpenGL:
		//float xx = 2.0f / (right - left);
		//float yy = 2.0f / (top - bottom);
		//float zz = -2.0f / (farClip - nearClip);
		//float xw = -(right + left) / (right - left);
		//float yw = -(top + bottom) / (top - bottom);
		//float zw = -(farClip + nearClip) / (farClip - nearClip);
		//
		//return Float4x4::Rows
		//(xx, 0.0f,   0.0f,   xw,
		// 0.0f, yy,   0.0f,   yw,
		// 0.0f, 0.0f,   zz,   zw,
		// 0.0f, 0.0f, 0.0f, 1.0f);

		// Vulkan:
		float xx = 2.0f / (right - left);
		float yy = 2.0f / (bottom - top);
		float zz = 1.0f / (nearClip - farClip);
		float xw = -(right + left) / (right - left);
		float yw = -(bottom + top) / (bottom - top);
		float zw = nearClip / (nearClip - farClip);

		return Float4x4::Rows
		(xx, 0.0f, 0.0f, xw,
		 0.0f, yy, 0.0f, yw,
		 0.0f, 0.0f, zz, zw,
		 0.0f, 0.0f, 0.0f, 1.0f);
	}



	// Access:
	float& Float4x4::operator[](int index)
	{
        assert(index >= 0 && index < 16);
		return data[index];
	}
	float Float4x4::operator[](int index) const
	{
        assert(index >= 0 && index < 16);
		return data[index];
	}
	float& Float4x4::operator[](const Index2& index)
	{
        assert(index.i >= 0 && index.i < 4);
        assert(index.j >= 0 && index.j < 4);
		return data[index.i + 4 * index.j];
	}
	float Float4x4::operator[](const Index2& index) const
	{
        assert(index.i >= 0 && index.i < 4);
        assert(index.j >= 0 && index.j < 4);
        return data[index.i + 4 * index.j];
	}
	Float4 Float4x4::GetRow(int index) const
	{
        assert(index >= 0 && index < 4);
        return Float4(data[index], data[index + 4], data[index + 8], data[index + 12]);
	}
	Float4 Float4x4::GetColumn(int index) const
	{
        assert(index >= 0 && index < 4);
        return Float4(data[4 * index], data[4 * index + 1], data[4 * index + 2], data[4 * index + 3]);
	}
	Float3 Float4x4::GetTranslation() const
	{
		return Float3(data[12], data[13], data[14]);
	}
	Float3 Float4x4::GetScale() const
	{
		if (!IsAffine())
			return Float3(GetColumn(0).Length(), GetColumn(1).Length(), GetColumn(2).Length());

		Float3x3 rotation;
		Float3x3 upper;
		DecomposeLinear(rotation, upper);
		return Float3(upper[{0, 0}], upper[{1, 1}], upper[{2, 2}]);
	}
	Float3 Float4x4::GetSkew() const
	{
		Float3 translation;
		Float3x3 rotation;
		Float3 skew;
		Float3 scale;
		DecomposeTRKS(translation, rotation, skew, scale);
		return skew;
	}
	Float3x3 Float4x4::GetRotation3x3() const
	{
		if (!IsAffine())
			return Float3x3::identity;

		Float3x3 rotation;
		Float3x3 upper;
		DecomposeLinear(rotation, upper);
		return rotation;
	}
	Float4x4 Float4x4::GetRotation4x4() const
	{
		return Float4x4(GetRotation3x3());
	}
	Float3x3 Float4x4::GetRotation3x3(Float3 scale) const
	{
		return GetRotation3x3(Float3::zero, scale);
	}
	Float4x4 Float4x4::GetRotation4x4(Float3 scale) const
	{
		return Float4x4(GetRotation3x3(scale));
	}
	Float3x3 Float4x4::GetRotation3x3(float scale) const
	{
		return GetRotation3x3(Float3(scale));
	}
	Float4x4 Float4x4::GetRotation4x4(float scale) const
	{
		return Float4x4(GetRotation3x3(scale));
	}
	Float3x3 Float4x4::GetRotation3x3(const Float3& skew, const Float3& scale) const
	{
		if (!IsAffine())
			return Float3x3::identity;

		// Align the orthonormal bases before and after rotation. This works even when a scale axis is zero.
		Float3x3 basis;
		Float3x3 upper;
		DecomposeLinear(basis, upper);
		const Float3x3 basisBeforeRotation = KS(skew, scale).GetRotation3x3();
		return basis * basisBeforeRotation.Transpose();
	}
	Float4x4 Float4x4::GetRotation4x4(const Float3& skew, const Float3& scale) const
	{
		return Float4x4(GetRotation3x3(skew, scale));
	}
	Float3x3 Float4x4::GetRotation3x3(const Float3& skew, float scale) const
	{
		return GetRotation3x3(skew, Float3(scale));
	}
	Float4x4 Float4x4::GetRotation4x4(const Float3& skew, float scale) const
	{
		return Float4x4(GetRotation3x3(skew, scale));
	}



	// Assignment:
	Float4x4& Float4x4::operator=(const Float4x4& other)
	{
		if (this != &other)
		{
			for (uint32_t i = 0; i < 16; i++)
				data[i] = other.data[i];
		}
		return *this;
	}
	Float4x4& Float4x4::operator=(Float4x4&& other) noexcept
	{
		if (this != &other)
		{
			for (uint32_t i = 0; i < 16; i++)
				data[i] = other.data[i];
		}
		return *this;
	}



	// Addition:
	Float4x4 Float4x4::operator+(const Float4x4& other) const
	{
		Float4x4 result;
		for (uint32_t i = 0; i < 16; i++)
			result.data[i] = data[i] + other.data[i];
		return result;
	}
	Float4x4& Float4x4::operator+=(const Float4x4& other)
	{
		for (uint32_t i = 0; i < 16; i++)
			data[i] += other.data[i];
		return *this;
	}



	// Substraction:
	Float4x4 Float4x4::operator-(const Float4x4& other) const
	{
		Float4x4 result;
		for (uint32_t i = 0; i < 16; i++)
			result.data[i] = data[i] - other.data[i];
		return result;
	}
	Float4x4& Float4x4::operator-=(const Float4x4& other)
	{
		for (uint32_t i = 0; i < 16; i++)
			data[i] -= other.data[i];
		return *this;
	}
	Float4x4 Float4x4::operator-() const
	{
		return Float4x4
		(-data[0], -data[1], -data[2], -data[3],
		 -data[4], -data[5], -data[6], -data[7],
		 -data[8], -data[9], -data[10], -data[11],
		 -data[12], -data[13], -data[14], -data[15]);
	}



	// Multiplication:
	Float4x4 Float4x4::operator*(const Float4x4& other) const
	{
		Float4x4 result;
		for (uint32_t i = 0; i < 4; i++)
			for (uint32_t j = 0; j < 4; j++)
				for (uint32_t k = 0; k < 4; k++)
					result[{i, j}] += (*this)[{i, k}] * other[{k, j}];
		return result;
	}
	Float4x4& Float4x4::operator*=(const Float4x4& other)
	{
		Float4x4 result = (*this) * other;
		*this = result;
		return *this;
	}
	Float4x4& Float4x4::operator*=(float scalar)
	{
		for (uint32_t i = 0; i < 16; i++)
			data[i] *= scalar;
		return *this;
	}



	// Division:
	Float4x4 Float4x4::operator/(float scalar) const
	{
        assert(scalar != 0.0f);
		Float4x4 result;
		for (uint32_t i = 0; i < 16; i++)
			result.data[i] = data[i] / scalar;
		return result;
	}
	Float4x4& Float4x4::operator/=(float scalar)
	{
        assert(scalar != 0.0f);
		for (uint32_t i = 0; i < 16; i++)
			data[i] /= scalar;
		return *this;
	}



	// Comparison:
	bool Float4x4::IsEpsilonEqual(const Float4x4& other, float absEpsilon, float relEpsilon) const
	{
        assert(absEpsilon > 0.0f);
        assert(relEpsilon > 0.0f);
		for (uint32_t i = 0; i < 16; i++)
			if (!math::IsEpsilonEqual(data[i], other.data[i], absEpsilon, relEpsilon))
				return false;
		return true;
	}
	bool Float4x4::operator==(const Float4x4& other) const
	{
		for (uint32_t i = 0; i < 16; i++)
			if (data[i] != other.data[i])
				return false;
		return true;
	}
	bool Float4x4::operator!=(const Float4x4& other) const
	{
		return !(*this == other);
	}



	// Friend functions:
	Float4x4 operator*(const Float4x4& a, float b)
	{
		Float4x4 result;
		for (uint32_t i = 0; i < 16; i++)
			result.data[i] = a.data[i] * b;
		return result;
	}
	Float4x4 operator*(float a, const Float4x4& b)
	{
		Float4x4 result;
		for (uint32_t i = 0; i < 16; i++)
			result.data[i] = a * b.data[i];
		return result;
	}
	Float4 operator*(const Float4x4& a, const Float4& b)
	{
		return Float4
		(a.data[0] * b.x + a.data[4] * b.y + a.data[ 8] * b.z + a.data[12] * b.w,
		 a.data[1] * b.x + a.data[5] * b.y + a.data[ 9] * b.z + a.data[13] * b.w,
		 a.data[2] * b.x + a.data[6] * b.y + a.data[10] * b.z + a.data[14] * b.w,
		 a.data[3] * b.x + a.data[7] * b.y + a.data[11] * b.z + a.data[15] * b.w);
	}
	Float4 operator*(const Float4& a, const Float4x4& b)
	{
		return Float4
		(a.x * b.data[ 0] + a.y * b.data[ 1] + a.z * b.data[ 2] + a.w * b.data[ 3],
		 a.x * b.data[ 4] + a.y * b.data[ 5] + a.z * b.data[ 6] + a.w * b.data[ 7],
		 a.x * b.data[ 8] + a.y * b.data[ 9] + a.z * b.data[10] + a.w * b.data[11],
		 a.x * b.data[12] + a.y * b.data[13] + a.z * b.data[14] + a.w * b.data[15]);
	}



	// Logging:
	std::string Float4x4::ToString(const char* format) const
	{
		std::string matrixFormat = "(";
		for (int i = 0; i < 16; ++i)
		{
			if (i > 0)
				matrixFormat += i % 4 == 0 ? " | " : ", ";
			matrixFormat += format;
		}
		matrixFormat += ")";

		int length = std::snprintf(nullptr, 0, matrixFormat.c_str(),
			data[0], data[1], data[2], data[3],
			data[4], data[5], data[6], data[7],
			data[8], data[9], data[10], data[11],
			data[12], data[13], data[14], data[15]);
		if (length < 0)
			throw std::runtime_error("Float4x4::ToString(...) failed to format the matrix.");

		std::string text(length, '\0');
		std::snprintf(text.data(), text.size() + 1, matrixFormat.c_str(),
			data[0], data[1], data[2], data[3],
			data[4], data[5], data[6], data[7],
			data[8], data[9], data[10], data[11],
			data[12], data[13], data[14], data[15]);
		return text;
	}
	std::string Float4x4::ToStringMatrixForm(const char* format) const
	{
		return "\n" + GetRow(0).ToString(format) + "\n" + GetRow(1).ToString(format) + "\n" + GetRow(2).ToString(format) + "\n" + GetRow(3).ToString(format);
	}
	std::ostream& operator<<(std::ostream& os, const Float4x4& value)
	{
		os << value.ToString();
		return os;
	}



	// Private Methods:
	Float3 Float4x4::GetScaledLinearColumn(int column) const
	{
		const Float3 value(GetColumn(column));
		const Float3 absolute = Float3::Abs(value);
		const float largest = math::Max(absolute.x, math::Max(absolute.y, absolute.z));
		if (largest == 0.0f)
			return value;

		// Scale by a power of two to that the largest absolute component lands in [1,2).
		const int32_t shift = -std::ilogb(largest);
		return Float3(std::scalbn(value.x, shift), std::scalbn(value.y, shift), std::scalbn(value.z, shift));
	}
	bool Float4x4::HasIndependentLinearColumns() const
	{
		Float3 nonzeroColumns[3];
		uint32_t count = 0;
		for (int column = 0; column < 3; column++)
		{
			const Float3 value = GetScaledLinearColumn(column);
			if (value != Float3::zero)
				nonzeroColumns[count++] = value;
		}
		if (count < 2)
			return true;

		const Float3& first = nonzeroColumns[0];
		const Float3& second = nonzeroColumns[1];
		const Float3 cross = Float3::Cross(first, second);

		// Bound the rounding error using the terms before cancellation.
		const Float3 firstAbs = Float3::Abs(first);
		const Float3 secondAbs = Float3::Abs(second);
		const Float3 productSums
		(
			firstAbs.y * secondAbs.z + firstAbs.z * secondAbs.y,
			firstAbs.z * secondAbs.x + firstAbs.x * secondAbs.z,
			firstAbs.x * secondAbs.y + firstAbs.y * secondAbs.x
		);
		constexpr float rankTolerance = 8.0f * std::numeric_limits<float>::epsilon();
		if (count == 2)
			return math::Abs(cross.x) > rankTolerance * productSums.x
				|| math::Abs(cross.y) > rankTolerance * productSums.y
				|| math::Abs(cross.z) > rankTolerance * productSums.z;

		const Float3& third = nonzeroColumns[2];
		const float errorBound = rankTolerance * Float3::Dot(productSums, Float3::Abs(third));
		return math::Abs(Float3::Dot(cross, third)) > errorBound;
	}
}