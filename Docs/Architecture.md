# PinDropEngine Architecture

Version: 0.1

## High-Level Overview

Application
|
|--- Game
|
|--- Engine
|
|--- Core
|--- Platform
|--- Renderer
|--- Assets
|--- ECS
|--- Audio
|--- Physics
|--- Scene
|--- Jobs

Dependencies should always flow downward.

A lower-level module must never depend on a higher-level module.

---

## Core

Responsibilities:

* Memory allocators
* Math library
* Logging
* Assertions
* Containers
* Utility code

The Core module should contain no rendering or gameplay code.

---

## Platform

Responsibilities:

* Window creation
* Input handling
* Timing
* File access
* Thread creation

Implementation:

SDL3

The Platform layer acts as a boundary between the operating system and the rest of the engine.

---

## Renderer

Responsibilities:

* GPU resource management
* Rendering
* Shader management
* Frame synchronization

Backend:

Vulkan

The renderer should expose a clean API to the rest of the engine.

Example:

```cpp
Renderer_BeginFrame();
Renderer_DrawMesh(...);
Renderer_EndFrame();
```

No gameplay logic should exist inside the renderer.

---

## Assets

Responsibilities:

* Asset loading
* Asset importing
* Asset lifetime management

Supported assets:

* Meshes
* Textures
* Materials
* Audio
* Shaders

Assets should be accessed through handles rather than raw pointers.

---

## ECS

Responsibilities:

* Entity management
* Component storage
* System execution

Entity representation:

```cpp
using Entity = uint32_t;
```

Components should be stored in contiguous memory whenever possible.

---

## Audio

Responsibilities:

* Sound playback
* Music playback
* Positional audio

Audio systems should not contain gameplay logic.

---

## Physics

Responsibilities:

* Collision detection
* Rigid body simulation

Initial implementation:

Jolt Physics

The physics module should remain independent from rendering.

---

## Scene

Responsibilities:

* World management
* Entity ownership
* Scene serialization

A Scene owns entities.

The ECS manages component data.

---

## Jobs

Responsibilities:

* Task scheduling
* Worker threads

Potential workloads:

* Asset loading
* Animation
* Visibility culling
* AI updates

---

## Ownership Model

Window
Owned by Platform

GPU Resources
Owned by Renderer

Assets
Owned by AssetManager

Entities
Owned by Scene

Components
Owned by ECS

This ownership structure should remain clear throughout the engine.
