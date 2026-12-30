#pragma once
#include "properties.h"
#include <entt/meta/fwd.hpp>
#include <optional>
#include <string>



// Forward declarations:
namespace emberCore
{
	class ResourceMap;
}



namespace emberEcs
{
	// Forward declarations:
	class CopyContext;



	struct PropertyMetadata
	{
	    std::string name;

		// Flags:
	    bool serializable = false;
	    bool inspectable = false;
	    bool readOnly = false;

		// Optional properties:
	    std::optional<RangeProperty> range{};
		bool (*pCopy)(const entt::meta_any& source, entt::meta_any& destination, const CopyContext& context) = nullptr;
		bool (*pMapResources)(entt::meta_any& source, entt::meta_any& destination, const std::string& ownerName, emberCore::ResourceMap& resourceMap) = nullptr;	// only set for properties that own resources.
	};
}