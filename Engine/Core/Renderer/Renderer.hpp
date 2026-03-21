#pragma once

#include <cstdlib>
#include <Engine/Core/Types.hpp>
#include <Engine/Core/Memory/Memory.hpp>
#include <Engine/Core/Window/Window.hpp>

#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

struct PVertex {
    f32 position[3];
    f32 normal[3];
};

struct PMesh {
    VkBuffer vertex_buffer;
    VkDeviceMemory vertex_memory;
    u32 vertex_count;
};

struct PUniformBuffer {
    f32 mvp[16];
};

struct PRenderer {
    PWindow* window;
    PMemoryArena* memory_arena;

    VkInstance instance;
    VkSurfaceKHR surface;

    VkPhysicalDevice physical_device;
    VkDevice device;

    VkQueue graphics_queue;
    VkQueue present_queue;

    u32 graphics_queue_index;
    u32 present_queue_index;

    VkSwapchainKHR swapchain;

    VkFormat       swapchain_format;
    VkExtent2D     swapchain_extent;

    u32            image_count;
    VkImage*       images;
    VkImageView*   image_views;

    VkPipelineLayout pipeline_layout;
    VkPipeline       pipeline;

    VkCommandPool    command_pool;
    VkCommandBuffer* command_buffers;

    VkSemaphore image_available;
    VkSemaphore render_finished;
    VkFence     in_flight;

    PFN_vkCmdBeginRendering vkCmdBeginRendering;
    PFN_vkCmdEndRendering   vkCmdEndRendering;

    VkDescriptorSetLayout descriptor_layout;
    VkDescriptorPool descriptor_pool;
    VkDescriptorSet descriptor_set;

    VkBuffer uniform_buffer;
    VkDeviceMemory uniform_memory;

    PMesh mesh;
};

struct PRendererCreateInfo {
    PWindow* window;
    PMemoryArena* arena;
};

PRenderer*  PRendererCreate(const PRendererCreateInfo* info);
void        PRendererDestroy(PRenderer* renderer);

void PRendererDraw(PRenderer* renderer);