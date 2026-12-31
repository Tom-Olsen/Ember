#pragma once
#include <cstddef>
#include <functional>
#include <stdint.h>



namespace emberEcs
{
	// Forward declarations:
	class Scene;



	class SceneHandle
	{
		// Friends:
		friend class Scene;
		friend struct std::hash<SceneHandle>;

	private: // Members:
		uint64_t m_runtimeId = 0;

	public: // Methods:
		// Constructor:
		SceneHandle() = default;

		// Access:
		bool IsValid() const;
		Scene* Get() const;
		Scene* operator->() const;

		// Comparison:
		bool operator==(const SceneHandle& other) const = default;

	private: // Methods:
		// Constructor:
		explicit SceneHandle(uint64_t runtimeId);
	};
}



// Hash support for unordered containers:
template<>
struct std::hash<emberEcs::SceneHandle>
{
	std::size_t operator()(const emberEcs::SceneHandle& handle) const;
};