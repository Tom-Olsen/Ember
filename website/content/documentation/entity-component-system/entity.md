# Entity
The `Entity` class is a basic container for components and child entities, forming a basic ancestral hierarchy.
Entities are differentiated by an `EntityId`, and their names are editable labels and may repeat.
[`EntityHandle`](#entityhandle) is the copyable reference to an entity.

Creation, lookup, and destruction go through the static [World](world.md#public-native-api) API.
`Destroy()` queues the entity and its descendants for destruction. `DestroyAndReparentChildren()` queues just the entity and moves its direct children up one level.
Destroying an entity immediately removes it from lookup and prevents its components from receiving further updates.
The application processes queued destruction at the end of the frame,
and all invoked [update callbacks](index.md#update-callbacks) will finish their execution.

## EntityHandle
An `EntityHandle` gives borrowed access to an entity.
Copies refer to the same instance, and a default-constructed handle is invalid.
If you are unsure whether the entity exists, check `IsValid()` before using `->`.

| Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `bool IsValid() const`       | Checks whether the handle resolves to a live entity. |
| `Entity* Get() const`        | Returns a borrowed pointer to the entity, or `nullptr` if the handle is invalid. |
| `Entity* operator->() const` | Resolves the handle through `Get()` for direct access to entity members. |
| `operator==(EntityHandle)`, `operator!=(EntityHandle)` | Compare the runtime identities held by two handles. |

## Transform
Each entity always comes with exactly one `Transform` component, which defines its position, rotation, scale, and skew in its parent's space.
`Entity` holds a reference to its transform, ensuring access to it even if the transform component is queued for destruction and thus all related handles have been invalidated.

Root entities have transforms in world space, the shared coordinate space of the `World`. Child entities have transforms relative to their parent.
The accessors for position, rotation, scale, and skew such as `GetPosition()` and `SetPosition()` are in parent space.
`SetRotation()` and `SetWorldRotation()` accept a rotation matrix or Euler angles in degrees or radians.
`GetWorldPosition()` and `SetWorldPosition()` access position in world space.
`GetLocalToWorldMatrix()` includes the full ancestor chain, and `SetLocalToWorldMatrix(const Float4x4&)` sets a transform from an affine matrix in world space.
Setting world position or the world matrix on a child requires an invertible parent world matrix.

World scale is read-only. Use `SetScale()` to edit scale in the entity's parent space.
For child entities, `GetWorldScale()` derives the scale from the world matrix with nonnegative X and Y scale and any reflection in Z.

The transform component is an exception to the multiple-component rule. Any entity can only ever have a single transform component, and it can't be removed.

## Hierarchy
Each entity has at most one parent. `GetChildren()` returns the direct children in attachment order, and `GetAncestors()` starts with the parent and ends at the root.
Passing a default-constructed `EntityHandle` to `SetParent()` makes the entity a root. Expired handles, circular relationships, and new parents whose world matrix has no inverse are ignored.
Reparenting preserves the child's world transform, including any skew needed to account for rotated, nonuniform scales. The child then inherits future transform changes from its new parent.
After reparenting, the child keeps its enabled flag and immediately inherits its [active state](index.md#active-state) from the new ancestor chain.

## Components
Besides the required transform component, you can attach any number of components to an entity, including multiple instances of the same component class.

## Copying entities
`Entity::Copy()` duplicates an entity and all its descendants, preserving child ordering.
`Entity::CopyWithoutChildren()` duplicates only the entity itself.
Both return a handle to the new entity. Omit the parent to create a root, or pass a parent to attach the copy in local space.
Each entity gets a new ID and keeps its name, enabled flag, local transform and [authored component properties](component.md#copying-components).

```cpp
EntityHandle hierarchy = root->Copy();
EntityHandle single = root->CopyWithoutChildren();
```

A copied handle follows its target if the target is part of the same copy operation. Otherwise it keeps its original live target.
An expired handle becomes an empty handle. This applies to entities, transforms and individual component instances, even when several have the same type.

For example, a directional light may use the second camera on a child entity for shadow cascades.
Copying the whole hierarchy points the new light at the second camera on the new child.
Copying the light's entity without its children keeps the original camera.

Both methods remap references automatically. Sometimes you also need to know what a particular source became, for example which new camera corresponds to a camera inside the copied hierarchy.
Pass a `CopyContext` to receive the mapping from every copied entity and component to its copy.

```cpp
CopyContext context;
EntityHandle duplicate = root->Copy(nullptr, &context);
ComponentHandle<Camera> copiedCamera = context.FindCopy(camera);
```

`FindCopy()` returns an empty handle for targets outside the copy. The context holds only handles, so it can be discarded after lookup.
If the source or the new parent expires, or a property cannot be copied, nothing is created. The copy returns an empty handle and clears the supplied context.
Once the copies are attached, their lifecycle callbacks run like those of any new entity. If a callback destroys the new root, the returned handle is no longer valid.

## Public native API
| Getters {: .nowrap-first-column } | Explanation |
| --- | --- |
| `bool GetIsEnabled()`                                 | Is the entity enabled? |
| `bool GetIsActive()`                                  | Are the entity and all its ancestors enabled? See [Active State](index.md#active-state). |
| `std::string GetName()`                               | Entity name. |
| `EntityId GetId()`                                    | EntityId of the entity. |
| `EntityHandle GetHandle() const`                      | Returns a handle to this entity. |
| `EntityHandle GetParent() const`                      | Parent EntityHandle, invalid for root entities. |
| `std::vector<EntityHandle>`<br>`GetChildren() const`  | Vector of all children's EntityHandles, empty if no children exist. |
| `std::vector<EntityHandle>`<br>`GetAncestors() const` | Vector of all ancestors' EntityHandles, empty if no ancestors exist. |
| `ComponentHandle<Transform>`<br>`GetTransform()`      | Transform of the entity relative to the parent's local space. It always exists. |

| Setters {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void SetIsEnabled(bool)`                           | Enables/disables the entity. |
| `void SetName(std::string)`                         | Renames the entity. Its EntityId and EntityHandles stay valid. |
| `void SetParent(EntityHandle)`                      | Sets a parent. The entity's world transform doesn't change, and the transform gets updated into the parent's local space. |
| `void SetChild(EntityHandle)`                       | Sets a child. The child entity's world transform doesn't change, and the transform gets updated into the parent's local space. |
| `void SetChildren`<br>`(const std::vector<EntityHandle>&)` | Applies `SetChild(EntityHandle)` to each supplied handle in order. |
| `EntityHandle Copy(Entity*)`                         | Copies the entity, its descendants and their components. The parent is optional. See [Copying entities](#copying-entities). |
| `EntityHandle Copy`<br>`(Entity*, CopyContext*)` | Also records the mapping for the entire hierarchy in the supplied context. |
| `EntityHandle CopyWithoutChildren(Entity*)`          | Copies only the entity and its components. The parent is optional. |
| `EntityHandle CopyWithoutChildren`<br>`(Entity*, CopyContext*)` | Also records the mapping for the entity and its components in the supplied context. |
| `void Destroy()`                                    | Queues the entity and all its descendants for destruction. Teardown runs from the leaves up, so each child and its components are destroyed before its parent. |
| `void DestroyAndReparentChildren()`                 | Queues the entity for destruction. Its direct children move to its parent or become root entities if it had no parent. They keep their world transforms. |

| Components {: .nowrap-first-column } | Explanation |
| --- | --- |
| `bool HasComponent<T>()`                                  | Does the entity have a component of type T attached to it? |
| `ComponentHandle<T>`<br>`GetComponent<T>(uint32_t)`       | Returns the component of type T at the given index, counting from 0 in attachment order. The default index is 0. Returns an invalid handle if the index is out of range. |
| `std::vector<ComponentHandle<T>>`<br>`GetComponents<T>()` | Returns all handles of type T attached to the entity in attachment order. |
| `ComponentHandle<T>`<br>`AddComponent<T>()`      | Default-constructs a component of type T, attaches it to the entity, calls `OnCreate()`, and returns a ComponentHandle to that component. |
| `ComponentHandle<T>`<br>`FindComponent<T>(ComponentId)`   | Resolves a ComponentId to a handle. Returns an invalid handle if the ID does not belong to a live component of type T on this entity. |
| `void RemoveComponent`<br>`(ComponentHandle<T>)`          | Detaches and disables the component immediately and queues it for destruction at the end of the frame. Expired handles, handles to another entity's component, and the required `Transform` are ignored. |

| Other Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void DetachChild`<br>`(EntityHandle)` | Detaches a child from this entity, turning it into a root entity. The child's world transform doesn't change. |