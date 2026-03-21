#pragma once

#include <cstdlib>
#include <Engine/Core/Types.hpp>
#include <Engine/Core/Memory/Memory.hpp>
#include <Engine/Core/Window/Window.hpp>

#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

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
};

struct PRendererCreateInfo {
    PWindow* window;
    PMemoryArena* arena;
};

PRenderer*  PRendererCreate(const PRendererCreateInfo* info);
void        PRendererDestroy(PRenderer* renderer);

void PRendererDraw(PRenderer* renderer);