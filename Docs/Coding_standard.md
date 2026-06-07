# PinDropEngine Coding Standard

Version: 0.1

## Naming

Types:

```cpp
Vec3
Transform
Renderer
AssetManager
```

Functions:

```cpp
Renderer_DrawMesh()
Scene_Load()
Asset_Get()
```

Variables:

```cpp
player_position
camera_rotation
delta_time
```

Constants:

```cpp
MAX_LIGHTS
MAX_ENTITIES
```

---

## File Layout

Header:

```cpp
#pragma once

#include ...

namespace PDE
{
}
```

Source:

```cpp
#include "file.h"

namespace PDE
{
}
```

One primary type per file.

---

## Classes

Classes should only be used when:

* Resource ownership exists
* RAII is beneficial
* Lifetime management is important

Examples:

```cpp
VulkanDevice
VulkanBuffer
Window
```

Most engine data should use structs.

---

## Memory

Avoid unnecessary heap allocations.

Prefer:

* Stack allocation
* Arena allocators
* Object pools

Avoid:

```cpp
new
delete
```

in gameplay and hot-path code.

---

## Error Handling

Assertions should be used for programmer errors.

Recoverable failures should return error information.

Never silently ignore errors.

---

## Comments

Explain why.

Do not explain obvious code.

Bad:

```cpp
// Increment i
i++;
```

Good:

```cpp
// Required because Vulkan command buffers become invalid after swapchain recreation.
```

---

## Formatting

Maximum line length:

120 characters

Indentation:

4 spaces

Braces:

```cpp
if (condition)
{
}
```

Consistency is more important than personal preference.

---

## Rule of Readability

Code is read more often than it is written.

When choosing between a clever solution and a readable solution, choose readability.
