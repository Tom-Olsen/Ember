#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <string>
#include <string_view>



namespace emberCommon
{
	/// <summary>
	/// Persistent identity of an asset, stored as a 128 bit UUID.
	/// File assets and built-in assets keep the same id across application restarts.
	/// The default value is invalid and denotes a resource that is not an asset.
	/// </summary>
	struct AssetId
	{
	public: // Members:
		uint64_t high = 0;
		uint64_t low = 0;

	public: // Methods:
		// Creates a random id (UUID version 4).
		static inline AssetId Generate()
		{
			std::random_device randomDevice;
			std::uniform_int_distribution<uint64_t> distribution;
			AssetId id{ distribution(randomDevice), distribution(randomDevice) };
			id.high = (id.high & 0xffffffffffff0fffull) | 0x0000000000004000ull;	// version 4
			id.low = (id.low & 0x3fffffffffffffffull) | 0x8000000000000000ull;		// RFC 9562 variant
			return id;
		}
		// Expects the form "550e8400-e29b-41d4-a716-446655440000". Returns an invalid id for any other text.
		static inline AssetId FromString(std::string_view text)
		{
			bool isValid = text.size() == 36;
			AssetId id;
			uint32_t digitCount = 0;
			for (size_t i = 0; i < text.size() && isValid; i++)
			{
				char character = text[i];
				if (i == 8 || i == 13 || i == 18 || i == 23)
				{
					isValid = character == '-';
					continue;
				}

				uint64_t digit = 0;
				if (character >= '0' && character <= '9')
					digit = character - '0';
				else if (character >= 'a' && character <= 'f')
					digit = character - 'a' + 10;
				else if (character >= 'A' && character <= 'F')
					digit = character - 'A' + 10;
				else
					isValid = false;

				uint64_t& half = digitCount < 16 ? id.high : id.low;
				half = (half << 4) | digit;
				digitCount++;
			}
			return isValid ? id : AssetId();
		}
		inline std::string ToString() const
		{
			constexpr std::string_view digits = "0123456789abcdef";
			std::string text;
			text.reserve(36);
			for (uint32_t i = 0; i < 32; i++)
			{
				if (i == 8 || i == 12 || i == 16 || i == 20)
					text.push_back('-');
				uint64_t half = i < 16 ? high : low;
				text.push_back(digits[(half >> (60 - 4 * (i % 16))) & 0xf]);
			}
			return text;
		}
		constexpr bool IsValid() const
		{
			return high != 0 || low != 0;
		}

		// Equality operator overloading:
		constexpr bool operator==(const AssetId& other) const = default;
	};
}



// Hash support for unordered containers:
template<>
struct std::hash<emberCommon::AssetId>
{
	std::size_t operator()(const emberCommon::AssetId& id) const noexcept
	{
		return std::hash<uint64_t>{}(id.high ^ (id.low * 0x9e3779b97f4a7c15ull));
	}
};