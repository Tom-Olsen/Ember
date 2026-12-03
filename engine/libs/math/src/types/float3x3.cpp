#include "float3x3.h"
#include "float3.h"
#include "float4x4.h"
#include "geometry3d.h"
#include "mathFunctions.h"
#include "uint3.h"
#include <cassert>
#include <cstdio>
#include <optional>
#include <ostream>
#include <stdexcept>



namespace emberMath
{
	// Public Methods:
	// Constructors:
	Float3x3::Float3x3(const float* const array)
	{
		for (uint32_t i = 0; i < 9; i++)
			data[i] = array[i];
	}
	Float3x3::Float3x3(const Float3x3& other)
	{
		for (uint32_t i = 0; i < 9; i++)
			data[i] = other.data[i];
	}
	Float3x3::Float3x3(const Float4x4& other)
	{
		data[0] = other.data[0]; data[3] = other.data[4]; data[6] = other.data[8];
		data[1] = other.data[1]; data[4] = other.data[5]; data[7] = other.data[9];
		data[2] = other.data[2]; data[5] = other.data[6]; data[8] = other.data[10];
	}



	// Static constructors:
	Float3x3 Float3x3::Rows(const Float3& row0, const Float3& row1, const Float3& row2)
	{
		return Float3x3
		(row0.x, row1.x, row2.x,
         row0.y, row1.y, row2.y,
         row0.z, row1.z, row2.z);
	}
	Float3x3 Float3x3::Rows
	(float row0x, float row0y, float row0z,
     float row1x, float row1y, float row1z,
     float row2x, float row2y, float row2z)
	{
		return Float3x3
		(row0x, row1x, row2x,
         row0y, row1y, row2y,
         row0z, row1z, row2z);
	}
	Float3x3 Float3x3::UpperTriangular(const Float3& diagonal, const Float3& offDiagonal)
	{
		return Rows
		(diagonal.x, offDiagonal.x, offDiagonal.y,
		 0.0f,       diagonal.y,    offDiagonal.z,
		 0.0f,       0.0f,          diagonal.z);
	}
	Float3x3 Float3x3::Columns(const Float3& column0, const Float3& column1, const Float3& column2)
	{
		return Float3x3
		(column0.x, column0.y, column0.z,
         column1.x, column1.y, column1.z,
         column2.x, column2.y, column2.z);
	}
	Float3x3 Float3x3::Columns
	(float column0x, float column0y, float column0z,
     float column1x, float column1y, float column1z,
     float column2x, float column2y, float column2z)
	{
		return Float3x3
		(column0x, column0y, column0z,
         column1x, column1y, column1z,
         column2x, column2y, column2z);
	}



	// Math operations:
	Float3x3 Float3x3::Transpose() const
	{
		return Float3x3
		(data[0], data[3], data[6],
		 data[1], data[4], data[7],
		 data[2], data[5], data[8]);
	}
	float Float3x3::Determinant() const
	{
		return data[0] * (data[4] * data[8] - data[5] * data[7])
			 - data[1] * (data[3] * data[8] - data[5] * data[6])
			 + data[2] * (data[3] * data[7] - data[4] * data[6]);
	}
	Float3x3 Float3x3::Inverse() const
	{
		float det = Determinant();
		return Inverse(det);
	}
	Float3x3 Float3x3::Inverse(float det) const
	{
		if (det == 0.0f)
			return Float3x3::zero;
		float invDet = 1.0f / det;
		return Float3x3::Columns
		(
			(data[4] * data[8] - data[5] * data[7]) * invDet,
			(data[2] * data[7] - data[1] * data[8]) * invDet,
			(data[1] * data[5] - data[2] * data[4]) * invDet,

			(data[5] * data[6] - data[3] * data[8]) * invDet,
			(data[0] * data[8] - data[2] * data[6]) * invDet,
			(data[2] * data[3] - data[0] * data[5]) * invDet,

			(data[3] * data[7] - data[4] * data[6]) * invDet,
			(data[1] * data[6] - data[0] * data[7]) * invDet,
			(data[0] * data[4] - data[1] * data[3]) * invDet
		);
	}
	bool Float3x3::IsEpsilonZero(float absEpsilon) const
	{
        assert(absEpsilon > 0.0f);
		for (uint32_t i = 0; i < 9; i++)
			if (!math::IsEpsilonZero(data[i], absEpsilon))
				return false;
		return true;
	}

	// Factors the matrix as a proper rotation times an upper triangular matrix.
	void Float3x3::DecomposeQR(Float3x3& rotation, Float3x3& upper) const
	{
		// Apply Givens rotations to eliminate entries below the diagonal.
		Float3x3 upperValues(*this);
		Float3x3 rotationValues = identity;

		for (uint32_t column = 0; column < 2; column++)
		{
			for (uint32_t row = 2; row > column; row--)
			{
				const float lower = upperValues[{row, column}];
				if (lower == 0.0f)
					continue;

				// Rescale the pair before squaring it to compute the rotation.
				const float higher = upperValues[{row - 1, column}];
				const float pairScale = math::Max(math::Abs(higher), math::Abs(lower));
				const float scaledHigher = higher / pairScale;
				const float scaledLower = lower / pairScale;
				const float scaledMagnitude = math::Sqrt(scaledHigher * scaledHigher + scaledLower * scaledLower);
				const float cosine = scaledHigher / scaledMagnitude;
				const float sine = scaledLower / scaledMagnitude;
				upperValues[{row - 1, column}] = pairScale * scaledMagnitude;
				upperValues[{row, column}] = 0.0f;
				for (uint32_t index = column + 1; index < 3; index++)
				{
					const float value = upperValues[{row - 1, index}];
					upperValues[{row - 1, index}] = cosine * value + sine * upperValues[{row, index}];
					upperValues[{row, index}] = cosine * upperValues[{row, index}] - sine * value;
				}
				for (uint32_t index = 0; index < 3; index++)
				{
					const float value = rotationValues[{index, row - 1}];
					rotationValues[{index, row - 1}] = cosine * value + sine * rotationValues[{index, row}];
					rotationValues[{index, row}] = cosine * rotationValues[{index, row}] - sine * value;
				}
			}
		}

		// Choose nonnegative X and Y diagonals while keeping the rotation right-handed.
		const float signX = upperValues[{0, 0}] < 0.0f ? -1.0f : 1.0f;
		const float signY = upperValues[{1, 1}] < 0.0f ? -1.0f : 1.0f;
		const float signs[3] = {signX, signY, signX * signY};
		for (uint32_t row = 0; row < 3; row++)
		{
			for (uint32_t column = 0; column < 3; column++)
			{
				rotation[{row, column}] = rotationValues[{row, column}] * signs[column];
				upper[{row, column}] = upperValues[{row, column}] * signs[row];
			}
		}
	}



	// Static math operations:
    Float3x3 Float3x3::Scale(Float3 scale)
    {
		return Float3x3::Rows
		(scale.x, 0.0f, 0.0f,
		 0.0f, scale.y, 0.0f,
		 0.0f, 0.0f, scale.z);
    }
    Float3x3 Float3x3::Scale(float scale)
    {
		return Scale(Float3(scale));
    }
	Float3x3 Float3x3::RotateX(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float3x3::Rows
		(1.0f, 0.0f, 0.0f,
		 0.0f, c, -s,
		 0.0f, s, c);
	}
	Float3x3 Float3x3::RotateY(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float3x3::Rows
		(c, 0.0f, s,
		 0.0f, 1.0f, 0.0f,
		 -s, 0.0f, c);
	}
	Float3x3 Float3x3::RotateZ(Radians angle)
	{
		float c = math::Cos(angle);
		float s = math::Sin(angle);
		return Float3x3::Rows
		(c, -s, 0.0f,
		 s, c, 0.0f,
		 0.0f, 0.0f, 1.0f);
	}
	Float3x3 Float3x3::Rotate(const Float3& axis, Radians angle)
	{
        assert(!axis.IsEpsilonZero());

		float c = math::Cos(angle);
		float s = math::Sin(angle);
		float t = 1.0f - c;
		Float3 normalizedAxis = axis.Normalize();
		float x = normalizedAxis.x;
		float y = normalizedAxis.y;
		float z = normalizedAxis.z;
		return Float3x3::Rows
		(x * x * t + c, x * y * t - z * s, x * z * t + y * s,
		 y * x * t + z * s, y * y * t + c, y * z * t - x * s,
		 z * x * t - y * s, z * y * t + x * s, z * z * t + c);
	}
	Float3x3 Float3x3::Rotate(const EulerRadians& angles, const Uint3& rotationOrder, CoordinateSpace space)
	{
		Float3x3 rot[3] = { RotateX(angles.GetX()), RotateY(angles.GetY()), RotateZ(angles.GetZ()) };
		if (space == CoordinateSpace::local)
			return rot[rotationOrder.x] * rot[rotationOrder.y] * rot[rotationOrder.z];
		// (space == CoordinateSpace::World)
		return rot[rotationOrder.z] * rot[rotationOrder.y] * rot[rotationOrder.x];
	}
	Float3x3 Float3x3::RotateFromTo(const Float3& from, const Float3& to)
	{
        assert(!from.IsEpsilonZero());
        assert(!to.IsEpsilonZero());

		Float3 f = from.Normalize();
		Float3 t = to.Normalize();
		if (f.IsEpsilonEqual(t))
			return Float3x3::identity;
		if (f.IsEpsilonEqual(-t))
		{
			std::optional<Float3> orthogonal = geometry3d::GetOrhtogonalVector(f);
			if (orthogonal.has_value())
				return Float3x3::Rotate(orthogonal.value(), Radians(math::pi));
            else
                return Float3x3::identity;
		}
		Float3 axis = Float3::Cross(f, t); // normalization not needed, as Rotate(...) will normalize it
		Radians angle = Float3::Angle(f, t);
		return Rotate(axis, angle);
	}
	Float3x3 Float3x3::RotateThreeLeg(const Float3& direction0Old, const Float3& direction0New, const Float3& direction1Old, const Float3& direction1New)
	{
        assert(!direction0Old.IsEpsilonZero());
        assert(!direction0New.IsEpsilonZero());
        assert(!direction1Old.IsEpsilonZero());
        assert(!direction1New.IsEpsilonZero());

		// Rotate direction0Old to direction0New:
		Float3 axis = Float3::Cross(direction0Old, direction0New);
		Radians angle0 = Float3::Angle(direction0Old, direction0New);
		Float3x3 rot0 = Rotate(axis, angle0);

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
            return Float3x3::identity;
		if (Float3::Dot(direction1New, otherOldRotated) < 0)
			angle1 += Radians(math::pi);

		// Rotate by angle around direction0New:
		Float3x3 rot1 = Float3x3::Rotate(direction0New, angle1);

		// Combine rotations:
		return rot1 * rot0;
	}



	// Access:
	float& Float3x3::operator[](int index)
	{
        assert(index >= 0 && index < 9);
		return data[index];
	}
	float Float3x3::operator[](int index) const
	{
        assert(index >= 0 && index < 9);
		return data[index];
	}
	float& Float3x3::operator[](const Index2& index)
	{
        assert(index.i >= 0 && index.i < 3);
        assert(index.j >= 0 && index.j < 3);
        return data[index.i + 3 * index.j];
	}
	float Float3x3::operator[](const Index2& index) const
	{
        assert(index.i >= 0 && index.i < 3);
        assert(index.j >= 0 && index.j < 3);
        return data[index.i + 3 * index.j];
	}
	Float3 Float3x3::GetRow(int index) const
	{
        assert(index >= 0 && index < 3);
        return Float3(data[index], data[index + 3], data[index + 6]);
	}
	Float3 Float3x3::GetColumn(int index) const
	{
        assert(index >= 0 && index < 3);
        return Float3(data[3 * index], data[3 * index + 1], data[3 * index + 2]);
	}



	// Assignment:
	Float3x3& Float3x3::operator=(const Float3x3& other)
	{
		if (this != &other)
		{
			for (uint32_t i = 0; i < 9; i++)
				data[i] = other.data[i];
		}
		return *this;
	}
	Float3x3& Float3x3::operator=(Float3x3&& other) noexcept
	{
		if (this != &other)
		{
			for (uint32_t i = 0; i < 9; i++)
				data[i] = other.data[i];
		}
		return *this;
	}



	// Addition:
	Float3x3 Float3x3::operator+(const Float3x3& other) const
	{
		Float3x3 result;
		for (uint32_t i = 0; i < 9; i++)
			result.data[i] = data[i] + other.data[i];
		return result;
	}
	Float3x3& Float3x3::operator+=(const Float3x3& other)
	{
		for (uint32_t i = 0; i < 9; i++)
			data[i] += other.data[i];
		return *this;
	}



	// Substraction:
	Float3x3 Float3x3::operator-(const Float3x3& other) const
	{
		Float3x3 result;
		for (uint32_t i = 0; i < 9; i++)
			result.data[i] = data[i] - other.data[i];
		return result;
	}
	Float3x3& Float3x3::operator-=(const Float3x3& other)
	{
		for (uint32_t i = 0; i < 9; i++)
			data[i] -= other.data[i];
		return *this;
	}
	Float3x3 Float3x3::operator-() const
	{
		return Float3x3
		(-data[0], -data[1], -data[2],
		 -data[3], -data[4], -data[5],
		 -data[6], -data[7], -data[8]);
	}



	// Multiplication:
	Float3x3 Float3x3::operator*(const Float3x3& other) const
	{
		Float3x3 result;
		for (uint32_t i = 0; i < 3; i++)
			for (uint32_t j = 0; j < 3; j++)
				for (uint32_t k = 0; k < 3; k++)
					result[{i, j}] += (*this)[{i, k}] * other[{k, j}];
		return result;
	}
	Float3x3& Float3x3::operator*=(const Float3x3& other)
	{
		Float3x3 result = (*this) * other;
		*this = result;
		return *this;
	}
	Float3x3& Float3x3::operator*=(float scalar)
	{
		for (uint32_t i = 0; i < 9; i++)
			data[i] *= scalar;
		return *this;
	}



	// Division:
	Float3x3 Float3x3::operator/(float scalar) const
	{
        assert(scalar != 0.0f);
		Float3x3 result;
		for (uint32_t i = 0; i < 9; i++)
			result.data[i] = data[i] / scalar;
		return result;
	}
	Float3x3& Float3x3::operator/=(float scalar)
	{
        assert(scalar != 0.0f);
		for (uint32_t i = 0; i < 9; i++)
			data[i] /= scalar;
		return *this;
	}



	// Comparison:
	bool Float3x3::IsEpsilonEqual(const Float3x3& other, float absEpsilon, float relEpsilon) const
	{
        assert(absEpsilon > 0.0f);
        assert(relEpsilon > 0.0f);
		for (uint32_t i = 0; i < 9; i++)
			if (!math::IsEpsilonEqual(data[i], other.data[i], absEpsilon, relEpsilon))
				return false;
		return true;
	}
	bool Float3x3::operator==(const Float3x3& other) const
	{
		for (uint32_t i = 0; i < 9; i++)
			if (data[i] != other.data[i])
				return false;
		return true;
	}
	bool Float3x3::operator!=(const Float3x3& other) const
	{
		return !(*this == other);
	}



	// Friend functions:
	Float3x3 operator*(const Float3x3& a, float b)
	{
		Float3x3 result;
		for (uint32_t i = 0; i < 9; i++)
			result.data[i] = a.data[i] * b;
		return result;
	}
	Float3x3 operator*(float a, const Float3x3& b)
	{
		Float3x3 result;
		for (uint32_t i = 0; i < 9; i++)
			result.data[i] = a * b.data[i];
		return result;
	}
	Float3 operator*(const Float3x3& a, const Float3& b)
	{
		return Float3
		(a.data[0] * b.x + a.data[3] * b.y + a.data[6] * b.z,
		 a.data[1] * b.x + a.data[4] * b.y + a.data[7] * b.z,
		 a.data[2] * b.x + a.data[5] * b.y + a.data[8] * b.z);
	}
	Float3 operator*(const Float3& a, const Float3x3& b)
	{
		return Float3
		(a.x * b.data[0] + a.y * b.data[1] + a.z * b.data[2],
		 a.x * b.data[3] + a.y * b.data[4] + a.z * b.data[5],
		 a.x * b.data[6] + a.y * b.data[7] + a.z * b.data[8]);
	}



	// Logging:
	std::string Float3x3::ToString(const char* format) const
	{
		std::string matrixFormat = "(";
		for (int i = 0; i < 9; ++i)
		{
			if (i > 0)
				matrixFormat += i % 3 == 0 ? " | " : ", ";
			matrixFormat += format;
		}
		matrixFormat += ")";

		int length = std::snprintf(nullptr, 0, matrixFormat.c_str(),
			data[0], data[1], data[2],
			data[3], data[4], data[5],
			data[6], data[7], data[8]);
		if (length < 0)
			throw std::runtime_error("Float3x3::ToString(...) failed to format the matrix.");

		std::string text(length, '\0');
		std::snprintf(text.data(), text.size() + 1, matrixFormat.c_str(),
			data[0], data[1], data[2],
			data[3], data[4], data[5],
			data[6], data[7], data[8]);
		return text;
	}
	std::string Float3x3::ToStringMatrixForm(const char* format) const
	{
		return "\n" + GetRow(0).ToString(format) + "\n" + GetRow(1).ToString(format) + "\n" + GetRow(2).ToString(format);
	}
	std::ostream& operator<<(std::ostream& os, const Float3x3& value)
	{
		os << value.ToString();
		return os;
	}
}