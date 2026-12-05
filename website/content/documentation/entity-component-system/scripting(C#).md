# Scripting (C#)
These notes track the planned C# scripting work for Ember.

## Runtime and API
- Host .NET in the native engine. The C++ ECS owns the world and schedules callbacks, including callbacks on managed components.
- Expose `World`, `Entity`, and `Transform` through C# wrappers. The wrappers use opaque runtime handles and call a C-compatible engine API.
- Write project components and built-in components such as cameras and lights as C# classes derived from `Component`. They can define fields, methods, and callback overrides.
- Expose entity creation and lookup, hierarchy and transform access, and add, find, and remove operations for components. Support multiple components of the same type and removal by instance.
- Let C# code access entity and component members through the wrappers. Expose validity checks for references that can expire after removal.
- Move `FixedUpdate()` between `Update()` and `LateUpdate()` when integrating the managed lifecycle.

## Component data and persistence
- Use .NET reflection to discover component types and the fields or properties that should be saved. Reuse that data for persistence, copy and paste, and blueprints.
- Define the API to save, unload, and reload an entity together with its descendants. Unloading removes the subtree from the live world, expires its runtime handles, and stops its callbacks. Keep the saved data available for reload.
- Preserve saved entity and component IDs across reloads. Reloaded instances get fresh runtime handles. Resolve saved references by ID so they can be restored after unloading and reloading.

## Editor copy and paste
- Support Ctrl+C on an entity in the hierarchy and Ctrl+V under a chosen parent or at the root. Give the pasted entity and its components fresh IDs.
- Preserve the entity's local transform values and saved component data. Let the new component instances build their runtime state through the normal lifecycle.

## Blueprints
- Define the API to save an entity and its descendants as a reusable blueprint and create linked instances of it.
- Propagate blueprint changes to linked instances.
- Allow an instance to detach so it and its descendants become independent of the blueprint.

## Verification
- Verify the application, editor, and project integrations. Cross-check the native and managed APIs and examples against the ECS documentation.