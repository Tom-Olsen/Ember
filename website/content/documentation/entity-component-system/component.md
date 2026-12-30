# Component
The `Component` class is the base class for components attached to an [entity](entity.md).
You can define a new component by deriving from `Component` and adding your own data and methods.

The world owns each component, and each component is attached to one entity.
An entity can have multiple components of the same type, and they are differentiated by the `ComponentId`, which is unique for each component.

`Entity::AddComponent<T>()` creates a component and returns a copyable `ComponentHandle<T>`.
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
Components may only have a default constructor, use it to set the component's default values.

`OnCreate()` runs after the component is attached and before `AddComponent<T>()` returns.
Here you have access to the owning entity and its transform and can initialize the resources your component needs.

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
You can also register a member directly with `.Property<&Health::m_hitPoints>("hitPoints")`, as shown in the [example](#examples) below.
The list of all available properties can be found here (link coming later).
Native code can look up the property with `Reflection::GetType<Camera>().GetProperty("fov")`.

The component registry calls `RegisterReflection()` on the first construction of an unregistered component type, including types first used during gameplay. The call runs after the constructor returns and before attachment.

## Copying components
When copying an entity with [`Entity::Copy()` or `Entity::CopyWithoutChildren()`](entity.md#copying-entities), each component attached to it is copied with it.
The registry default-constructs each component and copies the properties marked with `Serializable()` before attachment, including the inherited `isEnabled` flag.

If you register a member variable directly, the registry copies its value.
A property marked with `ReadOnly()` can still be copied through its setter.

`PropertyCopier<T>` calls the type's `Copy()` method if it provides one. Otherwise it uses the C++ copy constructor.

When copying a `std::vector<T>` or `std::array<T, N>`, the registry calls `PropertyCopier<T>::Copy()` for each element.
For `std::optional<T>`, it calls `PropertyCopier<T>::Copy()` only if the optional contains a value.
An empty optional stays empty.

Handles to entities, components and resources are a special case.
If a handle points to a target that is copied in the same operation, the copied handle points to its new counterpart. Otherwise it keeps pointing to the original.
See [copying entities](entity.md#copying-entities) for details.
If your own type contains handles, give it a `T Copy(const CopyContext& context) const` method instead and pass each handle through `context.Remap(handle)`.

Note that by default, copying a property registered with a getter and setter invokes both methods.
As a result, copying also triggers any side effects of these methods.
Keep in mind that the setter runs before the component is attached, so `GetEntity()` and `GetTransform()` return empty handles there.
The same goes for a handle passed to the setter, so store it and only resolve it in `OnCreate()`.
In case you do not want this, or you want to supply an alternative copy behaviour,
add `CopyWith()` to the property and provide it with a custom copy funciton.

- `CopyWith<&T::m_member>()` copies `m_member` directly without calling the getter or setter.
- `CopyWith<&T::CopyMember>()` calls `void CopyMember(const T& source)` on the new component, passing the original component as `source`.

Copied components go through the usual [lifecycle](#callbacks) once all copies are attached.
The only difference is the order: every copy receives `OnCreate()` before any copy receives `OnActivate()`.
In `OnCreate()` you can therefore already read the copied values of other components, but their own `OnCreate()` might not have run yet.
If you depend on resources another component creates in its `OnCreate()`, use `OnActivate()` instead.
C++ copy construction and assignment are deleted.

### Copying resources
Your component can either refer to a resource or own it.
A handle like `Material`, `Mesh` or `Texture2d` only refers to a resource, while `MaterialResource`, `MeshResource` or `Texture2dResource` is the resource itself.
Copying a handle does not create anything new, so the original and the copy keep sharing the same resource.
This is usually what you want for assets.

If your component owns a resource, the copied component gets its own one.
Register it just like any other property, and use `Serializable()` to also copy its contents.
This example shows a component with its own material:

```cpp
class Highlight : public Component
{
private:
	ForwardMaterialResource m_material;

public:
	void RegisterReflection() override
	{
		if (Reflection::IsRegistered<Highlight>())
			return;

		Component::RegisterReflection();
		Reflection::Register<Highlight>()
			.Base<Component>()
			.Property<&Highlight::m_material>("material")
				.Serializable();
	}
	void OnCreate() override
	{
		// A copied component already has its material:
		if (m_material.IsEmpty())
			m_material = AssetManager::GetMaterial<ForwardMaterial>("pbrForward")->Copy();
	}
};
```

Without `Serializable()` the `ForwardMaterialResource` of the copy starts empty, and you have to fill it yourself, for example in `OnCreate()`.
You can also own resources in a `std::vector`, `std::array` or `std::optional`.
Without `Serializable()` a copied vector or optional only contains what your constructor put in there, just like any other property.
Handles from elsewhere to the missing elements are cleared and you get a warning, so use `Serializable()` if you want to keep them.
Resources inside your own types are not found, so register each of them as a separate property.

You do not have to reconnect anything yourself.
Handles to a copied resource point to the new one, and so do the textures and buffers bound in your `CallProperties` and copied `MaterialResource`s.
The same goes for the shadow material, if you own that too.
If a texture or buffer starts empty, its binding falls back to the default, so bind it again once you have filled it.
A `MaterialResource` that is not copied, like a shared asset, stays as it is.

## Public native API
| Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void SetIsEnabled(bool)`                           | Enables or disables the component. |
| `const std::string& GetName()`                      | Name of the component. It is set automatically to the class name. |
| `bool GetIsEnabled()`                               | Is the component enabled? |
| `bool GetIsActive()`                                | Is the component enabled and its owning entity active? See [Active State](index.md#active-state). |
| `ComponentId GetId()`                               | ID of the component instance. |
| `ComponentHandle<Component> GetHandle()`            | Returns a handle to this component. |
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
    int m_hitPoints = 100;

public: // Methods:
    Health()
    {

    }

    void RegisterReflection() override
    {
        if (Reflection::IsRegistered<Health>())
            return;

        Component::RegisterReflection();
        Reflection::Register<Health>()
            .Base<Component>()
            .Property<&Health::m_hitPoints>("hitPoints").Serializable();
    }

    void ApplyDamage(int damage)
    {
        m_hitPoints -= damage;
    }
};
```

The [ECS example](index.md#examples) shows how to attach and use this component.