#include "copyContext.h"



namespace emberEcs
{
	// Public Methods:
	// Lookup:
	EntityHandle CopyContext::FindCopy(EntityHandle source) const
	{
		const auto it = m_entities.find(source);
		return it != m_entities.end() ? it->second : EntityHandle();
	}
	const emberCore::ResourceMap& CopyContext::GetResourceMap() const
	{
		return m_resources;
	}



	// Property copying:
	EntityHandle CopyContext::Remap(EntityHandle source) const
	{
		const EntityHandle copy = FindCopy(source);
		if (copy == EntityHandle())
			return source.IsValid() ? source : EntityHandle();
		return copy;
	}
}