#include "Renderer.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <vulkan/vulkan_win32.h>

#include <cstring>
#include <iterator>
#include <Engine/Core/Logger/Logger.hpp>
#include <Engine/Core/Filesystem/Filesystem.hpp>
#include <Engine/Shader/GLSL/Compiler.hpp>

#define RETURN_NULLPTR_IF_FAILED(expr)          \
    do {                                        \
        if (!(expr)) return nullptr;            \
    } while (0)


static bool PDS_RendererCreateInstance(PRenderer* renderer);
static bool PDS_RendererCreateSurface(PRenderer* renderer);
static bool PDS_RendererPickPhysicalDevice(PRenderer* renderer);
static bool PDS_RendererCreateDevice(PRenderer* renderer);
static bool PDS_RendererCreateSwapchain(PRenderer* renderer);
static bool PDS_RendererCreateCommands(PRenderer* renderer);
static bool PDS_RendererCreateSync(PRenderer* renderer);
static bool PDS_RendererCreatePipeline(PRenderer* renderer);
static VkShaderModule PDS_LoadShader(const PRenderer* renderer, const PShaderBytecode* shader_bytecode);

// Defs

static u32 PDS_FindMemoryType(PRenderer* renderer, u32 type_filter, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mem_props;
    vkGetPhysicalDeviceMemoryProperties(renderer->physical_device, &mem_props);

    for (u32 i = 0; i < mem_props.memoryTypeCount; i++) {
        if ((type_filter & (1 << i)) &&
            (mem_props.memoryTypes[i].propertyFlags & props) == props) {
            return i;
            }
    }

    PLOG_ERROR("Failed to find memory type");
    return 0;
}

static bool PDS_CreateUniformBuffer(PRenderer* renderer) {

    const VkBufferCreateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(PUniformBuffer),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    vkCreateBuffer(renderer->device, &buffer, nullptr, &renderer->uniform_buffer);

    VkMemoryRequirements mem_req;
    vkGetBufferMemoryRequirements(renderer->device, renderer->uniform_buffer, &mem_req);

    const VkMemoryAllocateInfo alloc = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = PDS_FindMemoryType(
            renderer,
            mem_req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        )
    };

    vkAllocateMemory(renderer->device, &alloc, nullptr, &renderer->uniform_memory);
    vkBindBufferMemory(renderer->device, renderer->uniform_buffer, renderer->uniform_memory, 0);

    return true;
}

static bool PDS_CreateDescriptor(PRenderer* renderer) {

    const VkDescriptorSetLayoutBinding binding = {
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT
    };

    const VkDescriptorSetLayoutCreateInfo layout = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &binding
    };

    vkCreateDescriptorSetLayout(renderer->device, &layout, nullptr, &renderer->descriptor_layout);

    const VkDescriptorPoolSize pool_size = {
        .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1
    };

    const VkDescriptorPoolCreateInfo pool = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &pool_size
    };

    vkCreateDescriptorPool(renderer->device, &pool, nullptr, &renderer->descriptor_pool);

    const VkDescriptorSetAllocateInfo alloc = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = renderer->descriptor_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &renderer->descriptor_layout
    };

    vkAllocateDescriptorSets(renderer->device, &alloc, &renderer->descriptor_set);

    const VkDescriptorBufferInfo buffer_info = {
        .buffer = renderer->uniform_buffer,
        .range = sizeof(PUniformBuffer)
    };

    const VkWriteDescriptorSet write = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = renderer->descriptor_set,
        .dstBinding = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .pBufferInfo = &buffer_info
    };

    vkUpdateDescriptorSets(renderer->device, 1, &write, 0, nullptr);

    return true;
}

static bool PDS_CreateVertexBuffer(PRenderer* renderer, PVertex* vertices, u32 count) {

    renderer->mesh.vertex_count = count;

    const VkBufferCreateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(PVertex) * count,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    vkCreateBuffer(renderer->device, &buffer, nullptr, &renderer->mesh.vertex_buffer);

    VkMemoryRequirements mem_req;
    vkGetBufferMemoryRequirements(renderer->device, renderer->mesh.vertex_buffer, &mem_req);

    const VkMemoryAllocateInfo alloc = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = PDS_FindMemoryType(
            renderer,
            mem_req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        )
    };

    vkAllocateMemory(renderer->device, &alloc, nullptr, &renderer->mesh.vertex_memory);
    vkBindBufferMemory(renderer->device, renderer->mesh.vertex_buffer, renderer->mesh.vertex_memory, 0);

    void* data;
    vkMapMemory(renderer->device, renderer->mesh.vertex_memory, 0, buffer.size, 0, &data);
    memcpy(data, vertices, buffer.size);
    vkUnmapMemory(renderer->device, renderer->mesh.vertex_memory);

    return true;
}

static bool PDS_RendererCreateInstance(PRenderer* renderer) {
    VkApplicationInfo app = {};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "PDS Engine";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName = "PDS Engine";
    app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion = VK_API_VERSION_1_3;

    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        "VK_KHR_win32_surface"
    };

#ifndef NDEBUG
    const char* layers[] = {
        "VK_LAYER_KHRONOS_validation"
    };
#endif

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &app;
#ifndef NDEBUG
    createInfo.enabledLayerCount = sizeof(layers)/sizeof(layers[0]);
    createInfo.ppEnabledLayerNames = layers;
#else
    createInfo.enabledLayerCount = 0;
    createInfo.ppEnabledLayerNames = nullptr;
#endif
    createInfo.enabledExtensionCount = sizeof(extensions)/sizeof(extensions[0]);
    createInfo.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateInstance(&createInfo, nullptr, &renderer->instance);

    if (result != VK_SUCCESS) {
        PLOG_ERROR("Failed to create vulkan instance: %d", result);
        return false;
    }

    PLOG_INFO("Vulkan Instance created!");
    return true;
}

static bool PDS_RendererCreateSurface(PRenderer* renderer) {

    VkWin32SurfaceCreateInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    info.hwnd = static_cast<HWND>(renderer->window->handle);
    info.hinstance = GetModuleHandle(nullptr);

    const VkResult result = vkCreateWin32SurfaceKHR(renderer->instance, &info, nullptr, &renderer->surface);

    if (result != VK_SUCCESS) {
        PLOG_ERROR("Failed to create vulkan surface: %d", result);
        return false;
    }

    PLOG_INFO("Vulkan Surface created!");
    return true;
}

static bool PDS_RendererPickPhysicalDevice(PRenderer* renderer) {

    u32 device_count = 0;
    vkEnumeratePhysicalDevices(renderer->instance, &device_count, nullptr);

    if (device_count == 0) {
        PLOG_ERROR("No Vulkan physical devices found");
        return false;
    }

    auto* devices = static_cast<VkPhysicalDevice *>(PMemoryArenaAlloc(renderer->memory_arena, sizeof(VkPhysicalDevice) * device_count));

    if (!devices) {
        PLOG_ERROR("Failed to allocate device list");
        return false;
    }

    vkEnumeratePhysicalDevices(renderer->instance, &device_count, devices);

    for (u32 i = 0; i < device_count; i++) {

        const VkPhysicalDevice device = devices[i];

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        PLOG_INFO("Found GPU: %s", props.deviceName);

        u32 queue_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);

        auto* queues = static_cast<VkQueueFamilyProperties *>(PMemoryArenaAlloc(renderer->memory_arena, sizeof(VkQueueFamilyProperties) * queue_count));

        if (!queues) {
            PLOG_ERROR("Failed to allocate queue family list");
            return false;
        }

        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queues);

        int graphics_index = -1;
        int present_index  = -1;

        for (u32 j = 0; j < queue_count; j++) {

            // Graphics queue
            if (queues[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                graphics_index = j;
            }

            // Present support
            VkBool32 present_support = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(
                device,
                j,
                renderer->surface,
                &present_support
            );

            if (present_support) {
                present_index = j;
            }
        }

        if (graphics_index != -1 && present_index != -1) {

            renderer->physical_device = device;
            renderer->graphics_queue_index = static_cast<u32>(graphics_index);
            renderer->present_queue_index  = static_cast<u32>(present_index);

            PLOG_INFO("Selected GPU: %s", props.deviceName);
            PLOG_INFO("Graphics Queue: %d | Present Queue: %d",
                      graphics_index, present_index);

            return true;
        }
    }

    PLOG_ERROR("No suitable GPU found");
    return false;
}

static bool PDS_RendererCreateDevice(PRenderer* renderer) {

    float priority = 1.0f;

    VkDeviceQueueCreateInfo queues[2] = {};
    u32 queue_count = 0;

    // Graphics queue
    queues[queue_count].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queues[queue_count].queueFamilyIndex = renderer->graphics_queue_index;
    queues[queue_count].queueCount = 1;
    queues[queue_count].pQueuePriorities = &priority;
    queue_count++;

    // Present queue (if different)
    if (renderer->present_queue_index != renderer->graphics_queue_index) {
        queues[queue_count].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queues[queue_count].queueFamilyIndex = renderer->present_queue_index;
        queues[queue_count].queueCount = 1;
        queues[queue_count].pQueuePriorities = &priority;
        queue_count++;
    }

    VkPhysicalDeviceVulkan13Features features13 = {};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.dynamicRendering = VK_TRUE;
    features13.synchronization2 = VK_TRUE;

    VkPhysicalDeviceFeatures features = {};

    const char* extensions[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    VkDeviceCreateInfo create = {};
    create.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    create.pNext = &features13;

    create.queueCreateInfoCount = queue_count;
    create.pQueueCreateInfos = queues;

    create.pEnabledFeatures = &features;

    create.enabledExtensionCount = 1;
    create.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateDevice(
        renderer->physical_device,
        &create,
        nullptr,
        &renderer->device
    );

    if (result != VK_SUCCESS) {
        PLOG_ERROR("Failed to create logical device: %d", result);
        return false;
    }

    vkGetDeviceQueue(renderer->device, renderer->graphics_queue_index, 0, &renderer->graphics_queue);
    vkGetDeviceQueue(renderer->device, renderer->present_queue_index, 0, &renderer->present_queue);

    PLOG_INFO("Logical device created!");
    return true;
}

static bool PDS_RendererCreateSwapchain(PRenderer* renderer) {

    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(renderer->physical_device, renderer->surface, &caps);

    u32 format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(renderer->physical_device, renderer->surface, &format_count, nullptr);

    auto* formats = static_cast<VkSurfaceFormatKHR *>(PMemoryArenaAlloc(renderer->memory_arena, sizeof(VkSurfaceFormatKHR) * format_count));

    vkGetPhysicalDeviceSurfaceFormatsKHR(renderer->physical_device, renderer->surface, &format_count, formats);

    VkSurfaceFormatKHR surface_format = formats[0];

    renderer->swapchain_format = surface_format.format;
    renderer->swapchain_extent = caps.currentExtent;

    VkSwapchainCreateInfoKHR create = {};
    create.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create.surface = renderer->surface;

    if (caps.maxImageCount > 0 && create.minImageCount > caps.maxImageCount) {
        create.minImageCount = caps.maxImageCount;
    }
    create.imageFormat = surface_format.format;
    create.imageColorSpace = surface_format.colorSpace;
    create.imageExtent = renderer->swapchain_extent;
    create.imageArrayLayers = 1;
    create.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    u32 indices[] = { renderer->graphics_queue_index, renderer->present_queue_index };

    if (renderer->graphics_queue_index != renderer->present_queue_index) {
        create.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        create.queueFamilyIndexCount = 2;
        create.pQueueFamilyIndices = indices;
    } else {
        create.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    create.preTransform = caps.currentTransform;
    create.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    create.clipped = VK_TRUE;

    if (vkCreateSwapchainKHR(renderer->device, &create, nullptr, &renderer->swapchain) != VK_SUCCESS) {
        PLOG_ERROR("Failed to create swapchain");
        return false;
    }

    vkGetSwapchainImagesKHR(renderer->device, renderer->swapchain, &renderer->image_count, nullptr);

    renderer->images = static_cast<VkImage *>(PMemoryArenaAlloc(renderer->memory_arena, sizeof(VkImage) * renderer->image_count));

    vkGetSwapchainImagesKHR(renderer->device, renderer->swapchain, &renderer->image_count, renderer->images);

    renderer->image_views = static_cast<VkImageView *>(PMemoryArenaAlloc(renderer->memory_arena, sizeof(VkImageView) * renderer->image_count));

    for (u32 i = 0; i < renderer->image_count; i++) {

        VkImageViewCreateInfo view = {};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = renderer->images[i];
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = renderer->swapchain_format;

        view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view.subresourceRange.levelCount = 1;
        view.subresourceRange.layerCount = 1;

        vkCreateImageView(renderer->device, &view, nullptr, &renderer->image_views[i]);
    }

    PLOG_INFO("Swapchain created!");
    return true;
}

static bool PDS_RendererCreateCommands(PRenderer* renderer) {

    VkCommandPoolCreateInfo pool = {};
    pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool.queueFamilyIndex = renderer->graphics_queue_index;
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    if (vkCreateCommandPool(renderer->device, &pool, nullptr, &renderer->command_pool) != VK_SUCCESS) {
        PLOG_ERROR("Failed to create command pool");
        return false;
    }

    renderer->command_buffers = static_cast<VkCommandBuffer *>(PMemoryArenaAlloc(renderer->memory_arena,
        sizeof(VkCommandBuffer) * renderer->image_count));

    VkCommandBufferAllocateInfo alloc = {};
    alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc.commandPool = renderer->command_pool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = renderer->image_count;

    if (vkAllocateCommandBuffers(renderer->device, &alloc, renderer->command_buffers) != VK_SUCCESS) {
        PLOG_ERROR("Failed to allocate command buffers");
        return false;
    }

    PLOG_INFO("Command buffers created!");
    return true;
}

static bool PDS_RendererCreateSync(PRenderer* renderer) {

    VkSemaphoreCreateInfo sem = {};
    sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    if (vkCreateSemaphore(renderer->device, &sem, nullptr, &renderer->image_available) != VK_SUCCESS ||
        vkCreateSemaphore(renderer->device, &sem, nullptr, &renderer->render_finished) != VK_SUCCESS) {
        PLOG_ERROR("Failed to create semaphores");
        return false;
        }

    VkFenceCreateInfo fence = {};
    fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    if (vkCreateFence(renderer->device, &fence, nullptr, &renderer->in_flight) != VK_SUCCESS) {
        PLOG_ERROR("Failed to create fence");
        return false;
    }

    PLOG_INFO("Sync objects created!");
    return true;
}

static bool PDS_RendererCreatePipeline(PRenderer* renderer) {

    PShaderBytecode* vert_bytecode = PGLSLCompile("../Assets/Shaders/Default/vert.glsl", "main", PSHADER_STAGE_VERTEX, renderer->memory_arena);
    PShaderBytecode* frag_bytecode = PGLSLCompile("../Assets/Shaders/Default/frag.glsl", "main", PSHADER_STAGE_FRAGMENT, renderer->memory_arena);

    if (!vert_bytecode || !frag_bytecode) {
        PLOG_ERROR("Failed to compile vertex shader");
        return false;
    }

    VkShaderModule vert = PDS_LoadShader(renderer, vert_bytecode);
    VkShaderModule frag = PDS_LoadShader(renderer, frag_bytecode);

    if (!vert || !frag) {
        PLOG_ERROR("Failed to load shaders");
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2] = {};

    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";

    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding = {
        .binding = 0,
        .stride = sizeof(PVertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    VkVertexInputAttributeDescription attributes[2] = {
        {
            .location = 0,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(PVertex, position)
        },
        {
            .location = 1,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(PVertex, normal)
        }
    };

    VkPipelineVertexInputStateCreateInfo vertex = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &binding,
        .vertexAttributeDescriptionCount = 2,
        .pVertexAttributeDescriptions = attributes
    };

    VkPipelineInputAssemblyStateCreateInfo assembly = {};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport = {};
    viewport.width  = static_cast<float>(renderer->swapchain_extent.width);
    viewport.height = static_cast<float>(renderer->swapchain_extent.height);
    viewport.maxDepth = 1.0f;

    VkRect2D scissor = {};
    scissor.extent = renderer->swapchain_extent;

    VkPipelineViewportStateCreateInfo viewport_state = {};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.pViewports = &viewport;
    viewport_state.scissorCount = 1;
    viewport_state.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo raster = {};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_BACK_BIT;
    raster.frontFace = VK_FRONT_FACE_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms = {};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState blend = {};
    blend.colorWriteMask = 0xF;

    VkPipelineColorBlendStateCreateInfo blend_state = {};
    blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend_state.attachmentCount = 1;
    blend_state.pAttachments = &blend;

    VkPipelineLayoutCreateInfo layout = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = &renderer->descriptor_layout
    };

    vkCreatePipelineLayout(renderer->device, &layout, nullptr, &renderer->pipeline_layout);

    VkPipelineRenderingCreateInfo rendering = {};
    rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachmentFormats = &renderer->swapchain_format;

    VkGraphicsPipelineCreateInfo pipe = {};
    pipe.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipe.pNext = &rendering;

    pipe.stageCount = 2;
    pipe.pStages = stages;

    pipe.pVertexInputState = &vertex;
    pipe.pInputAssemblyState = &assembly;
    pipe.pViewportState = &viewport_state;
    pipe.pRasterizationState = &raster;
    pipe.pMultisampleState = &ms;
    pipe.pColorBlendState = &blend_state;
    pipe.layout = renderer->pipeline_layout;

    if (vkCreateGraphicsPipelines(renderer->device, VK_NULL_HANDLE, 1, &pipe, nullptr, &renderer->pipeline) != VK_SUCCESS) {
        PLOG_ERROR("Failed to create pipeline");
        return false;
    }

    vkDestroyShaderModule(renderer->device, vert, nullptr);
    vkDestroyShaderModule(renderer->device, frag, nullptr);

    PLOG_INFO("Pipeline created!");
    return true;
}

static VkShaderModule PDS_LoadShader(const PRenderer* renderer, const PShaderBytecode* shader_bytecode) {

    VkShaderModuleCreateInfo create = {};
    create.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    create.codeSize = shader_bytecode->size;
    create.pCode = static_cast<u32*>(shader_bytecode->data);

    VkShaderModule module;
    if (vkCreateShaderModule(renderer->device, &create, nullptr, &module) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }

    return module;
}

PRenderer *PRendererCreate(const PRendererCreateInfo *info) {

    auto* renderer = static_cast<PRenderer*>(PMemoryArenaAlloc(info->arena, sizeof(PRenderer)));
    if (!renderer) {
        PLOG_ERROR("Failed to allocate renderer");
        return nullptr;
    }

    memset(renderer, 0, sizeof(PRenderer));

    renderer->window = info->window;
    renderer->memory_arena = info->arena;

    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateInstance(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateSurface(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererPickPhysicalDevice(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateDevice(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateSwapchain(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateCommands(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreateSync(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_CreateUniformBuffer(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_CreateDescriptor(renderer));
    RETURN_NULLPTR_IF_FAILED(PDS_RendererCreatePipeline(renderer));

    PVertex triangle[] = {
        {{0.0f, -0.5f, 0.0f}, {0,0,1}},
        {{0.5f,  0.5f, 0.0f}, {0,0,1}},
        {{-0.5f, 0.5f, 0.0f}, {0,0,1}},
    };

    PDS_CreateVertexBuffer(renderer, triangle, 3);

    return renderer;
}

void PRendererDestroy(PRenderer* renderer) {

    if (!renderer) return;

    // Ensure GPU is idle before destroying resources
    if (renderer->device) {
        vkDeviceWaitIdle(renderer->device);
    }

    if (renderer->pipeline) {
        vkDestroyPipeline(renderer->device, renderer->pipeline, nullptr);
    }

    vkDestroyBuffer(renderer->device, renderer->uniform_buffer, nullptr);
    vkFreeMemory(renderer->device, renderer->uniform_memory, nullptr);

    vkDestroyBuffer(renderer->device, renderer->mesh.vertex_buffer, nullptr);
    vkFreeMemory(renderer->device, renderer->mesh.vertex_memory, nullptr);

    vkDestroyDescriptorPool(renderer->device, renderer->descriptor_pool, nullptr);
    vkDestroyDescriptorSetLayout(renderer->device, renderer->descriptor_layout, nullptr);

    if (renderer->pipeline_layout) {
        vkDestroyPipelineLayout(renderer->device, renderer->pipeline_layout, nullptr);
    }

    if (renderer->image_views) {
        for (u32 i = 0; i < renderer->image_count; i++) {
            if (renderer->image_views[i]) {
                vkDestroyImageView(renderer->device, renderer->image_views[i], nullptr);
            }
        }
    }

    if (renderer->swapchain) {
        vkDestroySwapchainKHR(renderer->device, renderer->swapchain, nullptr);
    }

    if (renderer->command_pool) {
        vkDestroyCommandPool(renderer->device, renderer->command_pool, nullptr);
    }

    if (renderer->image_available) {
        vkDestroySemaphore(renderer->device, renderer->image_available, nullptr);
    }

    if (renderer->render_finished) {
        vkDestroySemaphore(renderer->device, renderer->render_finished, nullptr);
    }

    if (renderer->in_flight) {
        vkDestroyFence(renderer->device, renderer->in_flight, nullptr);
    }

    if (renderer->device) {
        vkDestroyDevice(renderer->device, nullptr);
    }

    if (renderer->surface) {
        vkDestroySurfaceKHR(renderer->instance, renderer->surface, nullptr);
    }

    if (renderer->instance) {
        vkDestroyInstance(renderer->instance, nullptr);
    }
}

void PRendererDraw(PRenderer* renderer) {

    vkWaitForFences(renderer->device, 1, &renderer->in_flight, VK_TRUE, UINT64_MAX);
    vkResetFences(renderer->device, 1, &renderer->in_flight);

    u32 image_index;
    vkAcquireNextImageKHR(
        renderer->device,
        renderer->swapchain,
        UINT64_MAX,
        renderer->image_available,
        VK_NULL_HANDLE,
        &image_index
    );

    VkCommandBuffer cmd = renderer->command_buffers[image_index];
    vkResetCommandBuffer(cmd, 0);

    const VkCommandBufferBeginInfo begin = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
    };

    vkBeginCommandBuffer(cmd, &begin);

    const VkImageMemoryBarrier2 barrier1 = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
        .srcAccessMask = 0,
        .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .image = renderer->images[image_index],
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };

    const VkDependencyInfo dep1 = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier1
    };

    vkCmdPipelineBarrier2(cmd, &dep1);

    const VkClearValue clear = {
        .color = {{0.1f, 0.1f, 0.1f, 1.0f}}
    };

    const VkRenderingAttachmentInfo color = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = renderer->image_views[image_index],
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = clear
    };

    const VkRenderingInfo rendering = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea = { .extent = renderer->swapchain_extent },
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &color
    };

    vkCmdBeginRendering(cmd, &rendering);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, renderer->pipeline);

    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(cmd, 0, 1, &renderer->mesh.vertex_buffer, offsets);

    vkCmdBindDescriptorSets(
        cmd,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        renderer->pipeline_layout,
        0,
        1,
        &renderer->descriptor_set,
        0,
        nullptr
    );

    vkCmdDraw(cmd, renderer->mesh.vertex_count, 1, 0, 0);

    vkCmdEndRendering(cmd);

    const VkImageMemoryBarrier2 barrier2 = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_NONE,
        .dstAccessMask = 0,
        .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        .image = renderer->images[image_index],
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };

    const VkDependencyInfo dep2 = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier2
    };

    vkCmdPipelineBarrier2(cmd, &dep2);

    vkEndCommandBuffer(cmd);

    const VkSemaphore wait[] = { renderer->image_available };
    const VkPipelineStageFlags stage[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    const VkSemaphore signal[] = { renderer->render_finished };

    PUniformBuffer ubo = {};
    for (int i = 0; i < 16; i++) {
        ubo.mvp[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }

    void* data;
    vkMapMemory(renderer->device, renderer->uniform_memory, 0, sizeof(ubo), 0, &data);
    memcpy(data, &ubo, sizeof(ubo));
    vkUnmapMemory(renderer->device, renderer->uniform_memory);

    const VkSubmitInfo submit = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = wait,
        .pWaitDstStageMask = stage,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = signal
    };

    vkQueueSubmit(renderer->graphics_queue, 1, &submit, renderer->in_flight);

    const VkPresentInfoKHR present = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = signal,
        .swapchainCount = 1,
        .pSwapchains = &renderer->swapchain,
        .pImageIndices = &image_index
    };

    vkQueuePresentKHR(renderer->present_queue, &present);
}