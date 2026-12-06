#pragma once
#include "properties.h"
#include <optional>
#include <string>



namespace emberEcs
{
	struct PropertyMetadata
	{
	    std::string name;

		// Flags:
	    bool serializable = false;
	    bool inspectable = false;
	    bool readOnly = false;

		// Optional properties:
	    std::optional<RangeProperty> range{};
	};
}