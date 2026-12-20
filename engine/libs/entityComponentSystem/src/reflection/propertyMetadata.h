#pragma once
#include "properties.h"
#include <entt/meta/fwd.hpp>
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
		bool (*pCopy)(const entt::meta_any& source, entt::meta_any& destination) = nullptr;
	};
}