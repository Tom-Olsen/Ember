#pragma once
#include <stdint.h>



namespace emberEcs
{
	// Selects which entities a search returns:
	enum class ActivityFilter : uint8_t
	{
		active,
		inactive,
		all
	};
}