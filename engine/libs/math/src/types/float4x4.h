#pragma once
#include "eulerRadians.h"
#include "mathConstants.h"
#include "radians.h"
#include "uint3.h"	// needed for default value: rotationOrder = Uint3(1, 0, 2)
#include <string>



namespace emberMath
{
	// Forward declarations:
	struct Float3;
	struct Float4;
	struct Float3x3;



	struct Float4x4
	{
		// 4 rows 4 columns matrix with column major order:
		// xx yx zx wx   0  4   8 12   [0,0] [0,1] [0,2] [0,3]
		// xy yy zy wy = 1  5   9 13 = [1,0] [1,1] [1,2] [1,3]
		// xz yz zz wz   2  6  10 14   [2,0] [2,1] [2,2] [2,3]
		// xw yw zw ww   3  7  11 15   [3,0] [3,1] [3,2] [3,3]

	private:
		constexpr Float4x4
		(float xx, float xy, float xz, float xw,	// column 0
		 float yx, float yy, float yz, float yw,	// column 1
		 float zx, float zy, float zz, float zw,	// column 2
		 float wx, float wy, float wz, float ww)	// column 3
			: data{ xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, wx, wy, wz, ww } {}

	public:
		// Members:
        static constexpr int size = 16;
		float data[size];

		// Constructors:
		constexpr Float4x4() : data{} {}
		constexpr Float4x4(float value)
			: data{ value, value, value, value, value, value, value, value,
					value, value, value, value, value, value, value, value } {}
		Float4x4(const float* const array);
		explicit Float4x4(const Float3x3& other);
		Float4x4(const Float4x4& other);

		// Static constructors:
		static Float4x4 Rows(const Float4& row0, const Float4& row1, const Float4& row2, const Float4& row3);
		static Float4x4 Rows
		(float row0x, float row0y, float row0z, float row0w,
		 float row1x, float row1y, float row1z, float row1w,
		 float row2x, float row2y, float row2z, float row2w,
		 float row3x, float row3y, float row3z, float row3w);
		static Float4x4 Columns(const Float4& column0, const Float4& column1, const Float4& column2, const Float4& column3);
		static Float4x4 Columns
		(float column0x, float column0y, float column0z, float column0w,
		 float column1x, float column1y, float column1z, float column1w,
		 float column2x, float column2y, float column2z, float column2w,
		 float column3x, float column3y, float column3z, float column3w);

		// Math operations:
		Float4x4 Transpose() const;
		float Determinant() const;
		Float4x4 Inverse() const;
		Float4x4 Inverse(float det) const;
		bool IsEpsilonZero(float absEpsilon = math::absEpsilon) const;
		bool IsAffine(float absEpsilon = math::absEpsilon) const;			// all entries are finite and last row ~(0, 0, 0, 1).
		bool HasSkew(float absEpsilon = math::absEpsilon) const;			// checks for nonorthogonal axes in an affine amtrix.
		void DecomposeLinear(Float3x3& rotation, Float3x3& upper) const;	// factors the upper-left 3x3 into a proper rotation and an upper triangular stretch.
		bool DecomposeTRKS(Float3& translation, Float3x3& rotation, Float3& skew, Float3& scale) const;
		bool DecomposeTRKS(Float3& translation, Float4x4& rotation, Float3& skew, Float3& scale) const;

		// Static math operations:
		static Float4x4 RotateX(Radians angle);
		static Float4x4 RotateY(Radians angle);
		static Float4x4 RotateZ(Radians angle);
		static Float4x4 Rotate(const Float3& axis, Radians angle);
		static Float4x4 Rotate(const EulerRadians& angles, const Uint3& rotationOrder = Uint3(1, 0, 2), CoordinateSpace space = CoordinateSpace::local);
		static Float4x4 RotateFromTo(const Float3& from, const Float3& to);
		static Float4x4 RotateThreeLeg(const Float3& direction0Old, const Float3& direction0New, const Float3& direction1Old, const Float3& direction1New);
		static Float4x4 Translate(const Float3& translation);
		static Float4x4 Scale(const Float3& scale);
		static Float4x4 Scale(float scale);
		static Float4x4 Skew(const Float3& skew);	// skew(K) components are xy, xz, and yz.
		static Float4x4 KS(const Float3& skew, const Float3& scale);
		static Float4x4 KS(const Float3& skew, float scale);
		static Float4x4 TR(const Float3& position, const Float3x3& rotationMatrix);
		static Float4x4 TR(const Float3& position, const Float4x4& rotationMatrix);
		static Float4x4 TS(const Float3& position, const Float3& scale);
		static Float4x4 TS(const Float3& position, float scale);
		static Float4x4 RS(const Float3x3& rotationMatrix, const Float3& scale);
		static Float4x4 RS(const Float3x3& rotationMatrix, float scale);
		static Float4x4 RS(const Float4x4& rotationMatrix, const Float3& scale);
		static Float4x4 RS(const Float4x4& rotationMatrix, float scale);
		static Float4x4 RKS(const Float3x3& rotationMatrix, const Float3& skew, const Float3& scale);
		static Float4x4 RKS(const Float3x3& rotationMatrix, const Float3& skew, float scale);
		static Float4x4 RKS(const Float4x4& rotationMatrix, const Float3& skew, const Float3& scale);
		static Float4x4 RKS(const Float4x4& rotationMatrix, const Float3& skew, float scale);
		static Float4x4 TRS(const Float3& position, const Float3x3& rotationMatrix, const Float3& scale);
		static Float4x4 TRS(const Float3& position, const Float3x3& rotationMatrix, float scale);
		static Float4x4 TRS(const Float3& position, const Float4x4& rotationMatrix, const Float3& scale);
		static Float4x4 TRS(const Float3& position, const Float4x4& rotationMatrix, float scale);
		static Float4x4 TRKS(const Float3& position, const Float3x3& rotationMatrix, const Float3& skew, const Float3& scale);
		static Float4x4 TRKS(const Float3& position, const Float3x3& rotationMatrix, const Float3& skew, float scale);
		static Float4x4 TRKS(const Float3& position, const Float4x4& rotationMatrix, const Float3& skew, const Float3& scale);
		static Float4x4 TRKS(const Float3& position, const Float4x4& rotationMatrix, const Float3& skew, float scale);
		static Float4x4 Perspective(Radians fov, float aspectRatio, float nearClip, float farClip);
		static Float4x4 Orthographic(float left, float right, float bottom, float top, float nearClip, float farClip);

		// Access:
		float& operator[](int index);
		float operator[](int index) const;
		float& operator[](const Index2& index);
		float operator[](const Index2& index) const;
		Float4 GetRow(int index) const;
		Float4 GetColumn(int index) const;
		Float3 GetTranslation() const;
		Float3 GetScale() const;	// for affine matrices, returns the scale from QR with any reflection on Z.
		Float3 GetSkew() const;		// returns zero (no skew) when TRKS decomposition fails.
		Float3x3 GetRotation3x3() const;
		Float4x4 GetRotation4x4() const;
		Float3x3 GetRotation3x3(Float3 scale) const;
		Float4x4 GetRotation4x4(Float3 scale) const;
		Float3x3 GetRotation3x3(float scale) const;
		Float4x4 GetRotation4x4(float scale) const;
		Float3x3 GetRotation3x3(const Float3& skew, const Float3& scale) const;
		Float4x4 GetRotation4x4(const Float3& skew, const Float3& scale) const;
		Float3x3 GetRotation3x3(const Float3& skew, float scale) const;
		Float4x4 GetRotation4x4(const Float3& skew, float scale) const;

		// Assignment:
		Float4x4& operator=(const Float4x4& other);
		Float4x4& operator=(Float4x4&& other) noexcept;

		// Addition:
		Float4x4 operator+(const Float4x4& other) const;
		Float4x4& operator+=(const Float4x4& other);

		// Substraction:
		Float4x4 operator-(const Float4x4& other) const;
		Float4x4& operator-=(const Float4x4& other);
		Float4x4 operator-() const;

		// Multiplication:
		Float4x4 operator*(const Float4x4& other) const;
		Float4x4& operator*=(const Float4x4& other);
		Float4x4& operator*=(float scalar);

		// Division:
		Float4x4 operator/(float scalar) const;
		Float4x4& operator/=(float scalar);

		// Comparison:
		bool IsEpsilonEqual(const Float4x4& other, float absEpsilon = math::absEpsilon, float relEpsilon = math::relEpsilon) const;
		bool operator==(const Float4x4& other) const;
		bool operator!=(const Float4x4& other) const;

		// Friend functions:
		friend Float4x4 operator*(const Float4x4& a, float b);
		friend Float4x4 operator*(float a, const Float4x4& b);
		friend Float4 operator*(const Float4x4& a, const Float4& b);
		friend Float4 operator*(const Float4& a, const Float4x4& b);

		// Logging:
		std::string ToString(const char* format = "%g") const;
		std::string ToStringMatrixForm(const char* format = "%g") const;
		friend std::ostream& operator<<(std::ostream& os, const Float4x4& value);

		// Static members:
		static const Float4x4 zero;		// zero matrix.
		static const Float4x4 identity;	// identity matrix.
		static const Float4x4 maxValue;	// all entries are math::maxValue.
		static const Float4x4 minValue;	// all entries are math::minValue.

		// Rotations:
		static const Float4x4 rot45x;	// 45 degrees rotation around x-axis.
		static const Float4x4 rot45y;	// 45 degrees rotation around y-axis.
		static const Float4x4 rot45z;	// 45 degrees rotation around z-axis.
		static const Float4x4 rot90x;	// 90 degrees rotation around x-axis.
		static const Float4x4 rot90y;	// 90 degrees rotation around y-axis.
		static const Float4x4 rot90z;	// 90 degrees rotation around z-axis.
		static const Float4x4 rot135x;	// 135 degrees rotation around x-axis.
		static const Float4x4 rot135y;	// 135 degrees rotation around y-axis.
		static const Float4x4 rot135z;	// 135 degrees rotation around z-axis.
		static const Float4x4 rot180x;	// 180 degrees rotation around x-axis.
		static const Float4x4 rot180y;	// 180 degrees rotation around y-axis.
		static const Float4x4 rot180z;	// 180 degrees rotation around z-axis.
		static const Float4x4 rot225x;	// 225 degrees rotation around x-axis.
		static const Float4x4 rot225y;	// 225 degrees rotation around y-axis.
		static const Float4x4 rot225z;	// 225 degrees rotation around z-axis.
		static const Float4x4 rot270x;	// 270 degrees rotation around x-axis.
		static const Float4x4 rot270y;	// 270 degrees rotation around y-axis.
		static const Float4x4 rot270z;	// 270 degrees rotation around z-axis.
		static const Float4x4 rot315x;	// 315 degrees rotation around x-axis.
		static const Float4x4 rot315y;	// 315 degrees rotation around y-axis.
		static const Float4x4 rot315z;	// 315 degrees rotation around z-axis.

	private: // Methods:
		Float3 GetScaledLinearColumn(int column) const;
		bool HasIndependentLinearColumns() const;
	};

	// Static members:
	// Numbers:
	inline constexpr Float4x4 Float4x4::zero(0.0f);
	inline constexpr Float4x4 Float4x4::identity(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::maxValue(math::maxValue);
	inline constexpr Float4x4 Float4x4::minValue(math::minValue);

	// Rotations:
	inline constexpr Float4x4 Float4x4::rot45x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, -math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot45y(math::sqrt2Inv, 0.0f, -math::sqrt2Inv, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, math::sqrt2Inv, 0.0f, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot45z(math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, -math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot90x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot90y(0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot90z(0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot135x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, -math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot135y(-math::sqrt2Inv, 0.0f, -math::sqrt2Inv, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, math::sqrt2Inv, 0.0f, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot135z(-math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, -math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot180x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot180y(-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot180z(-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot225x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot225y(-math::sqrt2Inv, 0.0f, math::sqrt2Inv, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -math::sqrt2Inv, 0.0f, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot225z(-math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot270x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot270y(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot270z(0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot315x(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot315y(math::sqrt2Inv, 0.0f, math::sqrt2Inv, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -math::sqrt2Inv, 0.0f, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	inline constexpr Float4x4 Float4x4::rot315z(math::sqrt2Inv, -math::sqrt2Inv, 0.0f, 0.0f, math::sqrt2Inv, math::sqrt2Inv, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}