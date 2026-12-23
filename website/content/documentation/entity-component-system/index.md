
# Entity Component System
## Introduction
Ember's entity component system is the backbone of the scripting API,
which allows you to attach instances of custom `Component` classes to an `Entity`.
The native C++ guides explain how the ECS manages entities, components, and their lifecycles.
The [C# scripting notes](scripting%28C%23%29.md) outline the planned API for working with the ECS in gameplay code.

Ember has one [world](world.md), exposed through the static `World` class.
It is the orchestrating container which holds entities and the component registry.
Every frame, it loops over all components in the registry and invokes eligible [update](#update-callbacks) and [deferred](#deferred-callbacks) callbacks.

[Entities](entity.md#entity) are 'containers' for [components](component.md#component), although the components actually reside in the world's registry.
Entities can be attached to other entities, forming a hierarchical tree of parent-child relationships.
The same type of component can be attached to an entity multiple times, and each component instance is differentiated by an ID.

## IDs and handles
The world owns its entity objects and attached component instances.
`EntityHandle` and `ComponentHandle<T>` are copyable, non-owning references to specific live instances.
Use `->` to call methods on the instance, or `Get()` to retrieve a borrowed `Entity*` or `T*`.
Methods that return handles can return an invalid handle. Check `IsValid()` before using `->` when you are unsure whether the instance exists.

Handles stop resolving when their instance is queued for destruction. `World::Clear()` invalidates all remaining handles.
See [component callbacks](component.md#callbacks) for access to the owning entity and its transform during `OnDestroy()`.
`EntityId` and `ComponentId` identify entities and component instances in the world.

## Active State
Entities and components have an `isEnabled` boolean flag, which is for bookkeeping and can be queried via `GetIsEnabled()`.
An entity is active when it and all its ancestors are enabled.
A component is active when it is enabled and its owning entity is active.
Entities and components expose this effective state through `GetIsActive()`, and it determines eligibility for [update callbacks](#update-callbacks).

## Callbacks
### Lifecycle Callbacks
Each component exposes these virtual callback methods, which get called on their respective triggers:

| Callback {: .nowrap-first-column } | Explanation |
| --- | --- |
| `OnCreate()`  | Runs after attachment, including on disabled components. Entity and transform are available. When [copying entities](component.md#copying-components), all copied components are attached before the first `OnCreate()`. |
| `OnActivate()` | Runs when an initialized component becomes active. During copying, activation waits for all copies to finish `OnCreate()`. If the component becomes active during an update phase, it becomes eligible to participate in the next phase. |
| `OnDeactivate()` | Invoked immediately when `GetIsActive()` toggles from `true` to `false`. An update callback that is already running finishes. Destroying an active entity or component triggers deactivation before teardown. |
| `Start()` | Scheduled with the component’s first `OnActivate()`. The world invokes it once before the first [update callback](#update-callbacks) the component is eligible to join. A component that never becomes active skips `Start()` and receives `OnDestroy()` at teardown. `Start()` serves as a second initialization hook with access to other components. |

Note that the lifecycle callbacks do not have dedicated places within a frame from which they are invoked.
Each component's `Start()` runs just before its first eligible update callback.
Let `Update()` be the first eligible phase for two components `A` and `B`, with `A`beeing visited first.
The callback order would then be:

```text
A.Start()
A.Update()
B.Start()
B.Update()
```

### Update Callbacks
The update callbacks (phases) are special virtual methods that each component provides
and that you can override to achieve the desired behaviour.
Every frame, the world invokes these callbacks in exactly this order:

| Callback {: .nowrap-first-column } | Explanation |
| --- | --- |
| `EarlyUpdate()` | Runs every frame if `GetIsActive() == true`. |
| `Update()`      | Runs every frame if `GetIsActive() == true`. |
| `FixedUpdate()` | Runs every physics tick if `GetIsActive() == true`. A frame can contain zero or more physics ticks. |
| `LateUpdate()`  | Runs every frame if `GetIsActive() == true`. |

A component that becomes active in the middle of a frame will participate in the subsequent [update callbacks](#update-callbacks).
A component that becomes inactive in the middle of a frame finishes its current callback and skips following callbacks while inactive.
Each physics tick is a separate update phase, so a component that becomes active during one tick can participate in the next tick of the same frame.

### Deferred Callbacks
Some actions are deferred to the very end of the frame, after all update callbacks and rendering have finished.
This ensures consistent behaviour around resource lifetime and prevents objects from being destroyed while they are still referenced or processed by other engine subsystems.

| Callback {: .nowrap-first-column } | Explanation |
| --- | --- |
| `OnDestroy()`   | Components queued for destruction earlier in the frame do not receive their remaining update callbacks. Removal hides the component from lookup immediately, while an already-running callback can finish before teardown. <br> Component removal, entity destruction, and `World::Clear()` during application shutdown all use the same cleanup path. Each component that received `OnCreate()` gets one `OnDestroy()` before its C++ destructor, even if it was never active. A copy removed before its `OnCreate()` runs only its C++ destructor. Repeated destruction requests are ignored. |


## Examples
Here you can find example use cases for the public native (`C++`) API:

Entity creation and attaching a component:
```cpp
EntityHandle guard = World::CreateEntity("Guard");
ComponentHandle<Health> health = guard->AddComponent<Health>();
health->ApplyDamage(25);
```

Here are some examples of how a component's callbacks might be triggered (pseudocode).

A component is attached to an enabled entity and destroyed mid-frame.
```text
EntityHandle entity = World::CreateEntity("Guard", true)
ComponentHandle<T> comp = entity->AddComponent<T>()
	OnCreate()
	OnActivate()
First frame
	Start()
	EarlyUpdate()
	...
In a later frame, another component destroys comp during EarlyUpdate()
	OnDeactivate() runs immediately
	EarlyUpdate() finishes if already running
Frame ends
	OnDestroy()
```

An entity is created in a disabled state and enabled mid-frame.
```text
EntityHandle entity = World::CreateEntity("Guard", false)
ComponentHandle<T> comp = entity->AddComponent<T>()
	OnCreate()
A component on another entity calls entity->SetIsEnabled(true) during EarlyUpdate()
	OnActivate()
	Start()
	Update()
	FixedUpdate() (if a physics tick is due)
	LateUpdate()
```

A component disables its entity in its own `Update()` callback.
`OnDeactivate()` can change state that `Update()` still relies on:
```text
EntityHandle entity = World::CreateEntity("Guard", true)
ComponentHandle<T> comp = entity->AddComponent<T>()
	OnCreate()
	OnActivate()
Frame gets executed
	Start()
	EarlyUpdate()
	Update()
		GetEntity()->SetIsEnabled(false)
			OnDeactivate() runs immediately
		The rest of Update() still executes.
```