# PinDropEngine Design Philosophy

Version: 0.1

## Overview

PinDropEngine is a game engine that we made for Pin Drop Silence and other projects we will work on in the future.

The engine is designed to be simple work well and easy to maintain.

We also want it to be data-oriented.

It is not meant to compete with game engines like Unreal Engine or Unity.

Every feature in the engine must be useful to the project.

We want someone new to be able to understand the engine after reading the code for a days.

---

## Core Principles

### Simplicity First

The simplest solution that solves the problem correctly should be preferred.

Complexity should only be introduced when measurable benefits exist.

Avoid:

* Over-engineering
* Excessive abstraction
* Clever code
* Enterprise design patterns

---

### Data Over Objects

The engine favors data-oriented design.

Data and behavior should remain separate whenever possible.

Preferred:

```cpp
struct Transform
{
    Vec3 position;
    Quat rotation;
    Vec3 scale;
};

void Transform_Update(Transform* transform);
```

Avoid:

```cpp
class Transform
{
public:
    void Update();
};
```

unless object ownership or resource management requires it.

---

### Composition Over Inheritance

Inheritance creates rigid hierarchies.

Game objects should be built from components rather than inheritance chains.

Preferred:

Player

* Transform
* Camera
* CharacterController

Avoid:

Entity
-> Actor
-> Character
-> Player

---

### Explicit Ownership

Ownership must always be obvious.

Every resource should have a clearly defined owner.

Examples:

* AssetManager owns textures.
* Renderer owns GPU resources.
* Scene owns entities.

Avoid hidden ownership and shared ownership unless absolutely necessary.

---

### Performance Through Architecture

Performance should come from good design rather than micro-optimizations.

Preferred:

* Contiguous memory
* Cache-friendly layouts
* Arena allocators
* Structure-of-arrays storage

Avoid:

* Excessive heap allocations
* Deep inheritance
* Virtual dispatch in hot paths

---

### Platform Independence

The majority of the engine should not know which platform it is running on.

Platform-specific code should be isolated inside the Platform module.

---

### Renderer Isolation

The renderer backend is the only place where Vulkan should exist.

Gameplay code must never interact directly with Vulkan objects.

---

## Non Goals

PinDropEngine does not aim to provide:

* Visual scripting
* Large plugin ecosystems
* Reflection-heavy systems
* MMO networking
* General-purpose editor frameworks
* Every feature found in commercial engines

These systems may be added in the future if a project genuinely requires them.

---

## Decision Rule

Before adding a new system ask:

1. Does Pin Drop Silence need it?
2. Does it simplify development?
3. Can it be maintained long-term?

If any answer is "No", the feature should probably not be added.
