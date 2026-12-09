# World
Ember exposes a single world through the static `World` class.
Initialization and cleanup are automatically managed by the application layer (add link later) and are not a user concern.
The world owns the ECS registry, all entities, and their attached component instances.

## Registry
The world's registry tracks which entities exist and which component instances belong to each entity.
It lets the ECS resolve an entity ID to a live entity, query its components by type,
and find the instances that need callbacks or teardown.
An entity can have several components of the same type, and the registry tracks each instance separately.

Native code (`C++`) uses [runtime handles](index.md#ids-and-handles) to access live entities and components.
The registry stays internal so the world can enforce ownership and lifetime rules consistently.

## Public native API
| Getters {: .nowrap-first-column } | Explanation |
| --- | --- |
| `ComponentHandle<Camera>`<br>`GetActiveCamera()` | Returns the selected camera if it is live and active. Otherwise, returns an invalid handle. |
| `Bounds GetBounds()`                             | Combines the current world-space bounds of all live `MeshRenderer` components with a mesh, including inactive components. |
| `Bounds GetActiveBounds()`                       | Combines the current world-space bounds of active `MeshRenderer` components with a mesh. |

Both queries return default-constructed bounds if no mesh renderer contributes.

| Setters {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void SetActiveCamera`<br>`(ComponentHandle<Camera>)` | Selects the camera used for rendering. Pass a default-constructed handle to clear the selection. |

| Entity Methods {: .nowrap-first-column } | Explanation |
| --- | --- |
| `EntityHandle CreateEntity`<br>`(const std::string&, const Transform* = nullptr, bool = true, Entity* = nullptr)` | Creates an entity with a default transform or a copy of the supplied local transform. Pass `false` to create the entity disabled. A null parent creates a root entity. |
| `EntityHandle FindEntity(EntityId)`                       | Finds an entity by ID. A miss returns an invalid handle. |
| `std::vector<EntityHandle>`<br>`FindEntities(std::string)`| Finds all entities with that name. A miss returns an empty list. |
| `std::vector<EntityHandle>`<br>`GetEntities()`            | Returns all existing entities. |
| `uint32_t GetEntityCount()`                               | Number of entities in the world. |
| `void DestroyEntity(EntityId)`                            | Queues destruction of the entity and all its descendants by ID. All their handles stop resolving immediately. Teardown runs from the leaves up, so each child and its components are destroyed before its parent. |
| `void DestroyEntityAndReparentChildren`<br>`(EntityId)`   | Queues destruction of the entity by ID. Its handle stops resolving immediately. Direct children move to the destroyed entity's parent or become root entities if it had no parent. They keep their world transforms. |

## Private native API
The application layer (add link later) is a friend of `World` and uses its private native API.
The application initializes the world on startup, tears it down on shutdown,
and drives the [update](index.md#update-callbacks) and [deferred](index.md#deferred-callbacks) callbacks in the correct locations during the frame.

| Management {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void Init()`  | Initializes the component registry. |
| `void Clear()` | Stops accepting new entities, queues the remaining entities for destruction, and runs the same cleanup used at the end of a frame. |

Each update phase invokes `Start()` before the first update callback of any eligible component that hasn't  started yet.

| Update Callbacks {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void EarlyUpdate()` | Dispatched for all active components. |
| `void Update()`      | Dispatched for all active components. |
| `void FixedUpdate()` | Dispatched for all active components. A frame can contain zero or more physics ticks. |
| `void LateUpdate()`  | Dispatched for all active components. After the callbacks, the world passes the active camera's current transform and projection to the renderer if a camera is active. |

| Deferred Callbacks {: .nowrap-first-column } | Explanation |
| --- | --- |
| `void OnDestroy()` | Dispatched for all components queued for destruction, active or not. |