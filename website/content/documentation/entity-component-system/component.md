# Component
The `Component` class is the base class for components attached to an [entity](entity.md).
You can define a new component by deriving from `Component` and adding your own data and methods.

The world owns each component, and each component is attached to one entity.
An entity can have multiple components of the same type, and they are differentiated by the `ComponentId`, which is unique for each component.

`Entity::AddComponent<T>(Args&&...)` creates a component and returns a copyable `ComponentHandle<T>`.
`Get()` on the [component handle](#componenthandle) gives borrowed access to the component.
See [IDs and handles](index.md#ids-and-handles).
`Entity::RemoveComponent(ComponentHandle<T>)` queues the specified component for destruction, and its handle stops resolving immediately.

## ComponentHandle
A `ComponentHandle<T>` gives borrowed access to one component instance of type `T`.
Copies refer to the same instance, and a default-constructed handle is invalid.
If you are unsure whether the component exists, check `IsValid()` before using `->`.

| Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `bool IsValid() const`                                             | Checks whether the handle resolves to a live component. |
| `T* Get() const`                                                   | Returns a borrowed pointer to the component, or `nullptr` if the handle is invalid. |
| `T* operator->() const`                                            | Resolves the handle through `Get()` for direct access to component members. |
| `operator==(ComponentHandle<T>)`, `operator!=(ComponentHandle<T>)` | Compare the runtime identities held by two handles of the same type. |

## Callbacks
You can override the [lifecycle](index.md#lifecycle-callbacks), [update](index.md#update-callbacks), and [deferred](index.md#deferred-callbacks) callbacks to define how a component behaves.
Use the `C++` constructor to initialize the component's own data.
`OnCreate()` runs after the component is attached. Here you have access to the owning entity and its transform.
`Start()` runs before the first update callback. Here you have access to other components attached to the same entity.
`OnDestroy()` runs before the `C++` destructor and gives the component a chance to clean up.
During `OnDestroy()`, `GetEntity()` and `GetTransform()` provide access to the owning entity and its transform.
During that callback, these getters return temporary handles that expire as soon as the callback returns.
Previously expired handles stay expired.

## Reflection registration
The native C++ API does not provide an automatic component reflection system.
To add reflection metadata you have to register it yourself by including `reflection.h` and overriding `void RegisterReflection()`.
This example shows how you can register each member with dedicated getter/setter methods and assign it flags and properties.

```cpp
void Camera::RegisterReflection()
{
	if (Reflection::IsRegistered<Camera>())
		return;

	Component::RegisterReflection();
	Reflection::Register<Camera>()
		.Base<Component>()
		.Property<&Camera::GetFov, &Camera::SetFov>("fov")
			.Serializable().Inspectable().Range({1, 179})
		.Property<&Camera::GetAspectRatio, &Camera::SetAspectRatio>("aspectRatio")
			.Serializable().Inspectable();
}
```

`Component::RegisterReflection();` creates the base component reflection
and `.Base<Component>()` inherits it for your component, automatically adding the `isEnabled` property.
`Serializable()` marks the property for serialization, `Inspectable()` makes it visible in the inspector,
and `Range({min, max})` adds a range property to it.
To make a property read only either use `ReadOnly()`, or register it only with a getter, leaving the setter empty.
The list of all available properties can be found here (link coming later).
Native code can look up the property with `Reflection::GetType<Camera>().GetProperty("fov")`.

The component registry calls `RegisterReflection()` on the first construction of an unregistered component type, including types first used during gameplay. The call runs after the constructor returns and before attachment.

## Copying components
When copying an entity with [`Entity::Copy()` or `Entity::CopyWithoutChildren()`](entity.md#copying-entities), each component attached to it is copied with it.
The copy constructor of `Component` only copies the enabled flag.
The compiler-generated copy constructor of your component copies each of its members.
This includes entity and component handles, so they keep pointing at their original targets.
For components that have members that cannot be copied automatically, you need to implement the copy constructor yourself.
Copied components go through the usual [lifecycle](#callbacks) when attached.
C++ copy assignment is deleted.

## Public native API
| Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void SetIsEnabled(bool)`                           | Enables or disables the component. |
| `const std::string& GetName()`                      | Name of the component. It is set automatically to the class name. |
| `bool GetIsEnabled()`                               | Is the component enabled? |
| `bool GetIsActive()`                                | Is the component enabled and its owning entity active? See [Active State](index.md#active-state). |
| `ComponentId GetId()`                               | ID of the component instance. |
| `EntityHandle GetEntity()`                          | Handle to the owning entity. Safe to use in `OnCreate()`.|
| `ComponentHandle<Transform>`<br>`GetTransform()`    | Handle to the owning entity's `Transform` component. Safe to use in `OnCreate()`.|
| `ComponentHandle<T>`<br>`GetComponent<T>(uint32_t)` | Finds a component of type T on the same entity. The index defaults to 0 and follows the same attachment order as [`Entity::GetComponent<T>()`](entity.md#public-native-api). Returns an invalid handle if the index is out of range. Safe to use in `Start()`, but not in `OnCreate()`. |

All components also contain the [lifecycle](index.md#lifecycle-callbacks), [update](index.md#update-callbacks), and [deferred](index.md#deferred-callbacks) callbacks as virtual void methods:

	OnCreate()
	OnActivate()
	OnDeactivate()
	Start()
	EarlyUpdate()
	Update()
	FixedUpdate()
	LateUpdate()
	OnDestroy()

You can override these methods to achieve the desired behaviour.

## Examples
Here is a simple component that stores an entity's health.

```cpp
class Health : public Component
{
private: // Members:
    int m_hitPoints;

public: // Methods:
    explicit Health(int hitPoints)
        : m_hitPoints(hitPoints)
    {

    }

    void ApplyDamage(int damage)
    {
        m_hitPoints -= damage;
    }
};
```

The [ECS example](index.md#examples) shows how to attach and use this component.