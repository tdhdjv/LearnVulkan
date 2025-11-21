#ifndef VULKAN_PLATFORM_IMPL
#define VULKAN_PLATFORM_IMPL

#include "../define.c"
#include "../platform/window.c"
#include "vulkan_type.c"
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_wayland.h>

b8 platform_create_vulkan_surface(VulkanContext *context, const WindowState *windowState) {
  VkWaylandSurfaceCreateInfoKHR createInfo = {VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR};
  createInfo.surface = windowState->wayland.surface;
  createInfo.display = windowState->wayland.display;
  createInfo.flags = 0;
  
  VK_CHECK(vkCreateWaylandSurfaceKHR(context->instance, &createInfo, context->allocator, &context->surface));
  return true;
}

#endif
