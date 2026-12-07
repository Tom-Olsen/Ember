#pragma once
#include "reflectionBuilder.h"
#include "reflectionType.h"



namespace emberEcs
{
	class Reflection
	{
    public: // Methods:
		// Register new component type T:
        template<typename T>
        static ReflectionBuilder<T> Register();

    	// Getters:
    	template<typename T>
    	static bool IsRegistered();
    	template<typename T>
    	static ReflectionType GetType();
    	static ReflectionType GetType(std::string_view name);
    	static ReflectionType GetType(entt::id_type id);
		static ReflectionType GetType(const entt::type_info& typeInfo);
    	static std::vector<ReflectionType> GetTypes();

	private: // Methods:
		// Delete all constructors:
		Reflection() = delete;
		Reflection(const Reflection&) = delete;
		Reflection& operator=(const Reflection&) = delete;
		Reflection(Reflection&&) = delete;
		Reflection& operator=(Reflection&&) = delete;
		~Reflection() = delete;
	};
}
#include "reflection.inl"



// Example usage:
// Reflection::Register<Camera>()
//    .Property<&Camera::GetFov, &Camera::SetFov>("fov")
//    .Serializable();