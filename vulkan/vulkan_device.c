#ifndef VULKAN_DEVICE_IMPL
#define VULKAN_DEVICE_IMPL

#include "vulkan_type.c"

#include "../data_types/scratch.c"
#include "../data_types/array.c"
#include <vulkan/vulkan_core.h>

typedef struct {
  b8 graphics;
  b8 present;
  b8 compute;
  b8 transfer;

  //darray
  const char *extensionNames;
} VulkanPhysicalDeviceRequirements;

typedef struct {
  i32 graphicsQueueFamilyIndex;
  i32 presentQueueFamilyIndex;
  i32 computeQueueFamilyIndex;
  i32 transferQueueFamilyIndex;
} VulkanQueueFamilyInfo;

b8 physical_device_get_swapchain_support(Arena* arena, VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VulkanSwapchainSupportInfo *outSwapchainSupport) {
  VkSurfaceCapabilitiesKHR surfaceCapabilities;
  VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities));

  u32 formatCount = 0;
  VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, NULL));
  outSwapchainSupport->formats = array_arena_alloc(arena, VkSurfaceFormatKHR, formatCount);
  VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, outSwapchainSupport->formats));

  u32 presentModeCount = 0;
  VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, NULL));
  outSwapchainSupport->presentModes = array_arena_alloc(arena, VkPresentModeKHR, presentModeCount);
  VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, outSwapchainSupport->presentModes));

  VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &outSwapchainSupport->capabilities));
  if(formatCount == 0 || presentModeCount == 0) {
    return false;
  }
  return true;
}

u32 physical_device_get_score(
    Arena* arena, 
    VkPhysicalDevice physicalDevice,
    const VkSurfaceKHR surface,
    const VkPhysicalDeviceProperties *properties,
    const VkPhysicalDeviceFeatures *features,
    const VkPhysicalDeviceMemoryProperties *memory,

    const VulkanPhysicalDeviceRequirements *requirements,
    VulkanQueueFamilyInfo *outQueueFamilyInfo,
    VulkanSwapchainSupportInfo *outSwapchainSupport) {
  
  outQueueFamilyInfo->graphicsQueueFamilyIndex = -1;
  outQueueFamilyInfo->presentQueueFamilyIndex = -1;
  outQueueFamilyInfo->transferQueueFamilyIndex = -1;
  outQueueFamilyInfo->computeQueueFamilyIndex = -1;

  u32 score = 1;
  if(properties->deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
    score += 1E20;
  }

  u32 queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, VK_NULL_HANDLE);
  VkQueueFamilyProperties* queueFamilies = array_arena_alloc(arena, VkQueueFamilyProperties, queueFamilyCount);
  vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies);
  
  // If Possible have a dedicated compute, transfer and graphics queue
  // Have the present and graphics queue be the same
  b8 foundSeparateTransfer = false;
  b8 foundSeparateCompute = false;

  for(u32 i = 0; i < queueFamilyCount; i++) {
    VkQueueFlags queueFlags = array_index(VkQueueFamilyProperties, queueFamilies, i)->queueFlags;
    if(requirements->graphics) {
      if(outQueueFamilyInfo->graphicsQueueFamilyIndex == -1 && queueFlags & VK_QUEUE_GRAPHICS_BIT) {
        outQueueFamilyInfo->graphicsQueueFamilyIndex = i;
        if(requirements->present) { 
          outQueueFamilyInfo->presentQueueFamilyIndex = i;
        }
      }
    }
    if(requirements->compute) {
      if(queueFlags & VK_QUEUE_COMPUTE_BIT) {
        if(outQueueFamilyInfo->graphicsQueueFamilyIndex != i && outQueueFamilyInfo->transferQueueFamilyIndex != i) foundSeparateCompute = true;
        outQueueFamilyInfo->computeQueueFamilyIndex = i;
      }
    }
    if(requirements->transfer) {
      if(queueFlags & VK_QUEUE_TRANSFER_BIT) {
        if(outQueueFamilyInfo->graphicsQueueFamilyIndex != i && outQueueFamilyInfo->computeQueueFamilyIndex != i) foundSeparateTransfer = true;
        outQueueFamilyInfo->transferQueueFamilyIndex = i;
      }
    }
  }
  //if they found a separate compute and transfer then it is higher scoring
  score += (foundSeparateCompute + foundSeparateTransfer) * 1E10;

  //memory
  for(u32 j = 0; j < memory->memoryHeapCount; j++) {
    score += memory->memoryHeaps[j].size;
  }

  //if they didn't meet the requirments they get 0 points
  if(requirements->graphics && outQueueFamilyInfo->graphicsQueueFamilyIndex == -1) score = 0;
  if(requirements->present && outQueueFamilyInfo->presentQueueFamilyIndex == -1) score = 0;
  if(requirements->compute && outQueueFamilyInfo->computeQueueFamilyIndex == -1) score = 0;
  if(requirements->transfer && outQueueFamilyInfo->transferQueueFamilyIndex == -1) score = 0;
  
  //swapchain supports
  b8 isSwapchainSupported = physical_device_get_swapchain_support(arena, physicalDevice, surface, outSwapchainSupport);
  if(!isSwapchainSupported) score = 0;

  return score;
}

b8 physical_device_select(Arena* arena, VulkanContext *context) {
  VkPhysicalDevice bestPhysicalDevice;
  VulkanQueueFamilyInfo bestQueueFamilyInfo;
  VulkanSwapchainSupportInfo bestSwapchainSupportInfo;
  VkPhysicalDeviceProperties bestProperties;
  VkPhysicalDeviceFeatures bestFeatures;
  VkPhysicalDeviceMemoryProperties bestMemory;

  u32 bestScore = 0;

  u32 gpuCount = 0;
  with_scratch(scratch,

  VK_CHECK(vkEnumeratePhysicalDevices(context->instance, &gpuCount, NULL));
  VkPhysicalDevice *gpus = array_arena_alloc(scratch, VkPhysicalDevice, gpuCount);
  VK_CHECK(vkEnumeratePhysicalDevices(context->instance, &gpuCount, gpus));

  // TODO: make the requirement custom
  VulkanPhysicalDeviceRequirements requirements;
  requirements.graphics = true;
  requirements.present = true;
  requirements.transfer = true;
  requirements.compute = false;

  VulkanQueueFamilyInfo queueFamilyInfo;
  VulkanSwapchainSupportInfo swapchainSupportInfo;

  for(u32 i = 0; i < gpuCount; i++) {
    VkPhysicalDevice currentPhysicalDevice = *array_index(VkPhysicalDevice, gpus, i); 

    VkPhysicalDeviceProperties currentProperties;
    VkPhysicalDeviceFeatures currentFeatures;
    VkPhysicalDeviceMemoryProperties currentMemory;

    vkGetPhysicalDeviceProperties(currentPhysicalDevice, &currentProperties);
    vkGetPhysicalDeviceFeatures(currentPhysicalDevice, &currentFeatures);
    vkGetPhysicalDeviceMemoryProperties(currentPhysicalDevice, &currentMemory);

    u32 score = physical_device_get_score(scratch, 
        currentPhysicalDevice,
        context->surface,
        &currentProperties,
        &currentFeatures,
        &currentMemory,
        &requirements, 
        &queueFamilyInfo,
        &swapchainSupportInfo);
    if(score > bestScore) {
      bestPhysicalDevice = currentPhysicalDevice;
      bestProperties = currentProperties;
      bestFeatures = currentFeatures;
      bestMemory = currentMemory;
      bestQueueFamilyInfo = queueFamilyInfo;
      bestSwapchainSupportInfo = swapchainSupportInfo;
    }
  }
  // Allocate the data needed in the arena
  context->device.physicalDevice = bestPhysicalDevice;
  context->device.properties = bestProperties;
  context->device.features = bestFeatures;
  context->device.memory = bestMemory;

  context->device.graphicsQueueIndex = queueFamilyInfo.graphicsQueueFamilyIndex;
  context->device.presentQueueIndex = queueFamilyInfo.presentQueueFamilyIndex;
  context->device.transferQueueIndex = queueFamilyInfo.transferQueueFamilyIndex;
  context->device.computeQueueindex = queueFamilyInfo.computeQueueFamilyIndex;

  context->device.swapchainSupport.presentModes = array_arena_alloc(arena, VkPresentModeKHR, array_length(bestSwapchainSupportInfo.presentModes));
  context->device.swapchainSupport.formats = array_arena_alloc(arena, VkSurfaceFormatKHR, array_length(bestSwapchainSupportInfo.formats));
  context->device.swapchainSupport.capabilities = bestSwapchainSupportInfo.capabilities;

  memcpy(context->device.swapchainSupport.presentModes, bestSwapchainSupportInfo.presentModes, sizeof(VkPresentModeKHR)*array_length(bestSwapchainSupportInfo.presentModes));
  memcpy(context->device.swapchainSupport.formats, bestSwapchainSupportInfo.formats, sizeof(VkPresentModeKHR)*array_length(bestSwapchainSupportInfo.formats));
  ) 
  return bestScore != 0;
}

b8 device_create(Arena *arena, VulkanContext *context) {
  if(!physical_device_select(arena, context)) return false;
  with_scratch(scratch,
  VkDeviceQueueCreateInfo *queueCreateInfoList = array_arena_alloc(scratch, VkDeviceQueueCreateInfo, 3);
  for(u32 i = 0; i < 1; i++) {
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->pNext = VK_NULL_HANDLE;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->flags = 0;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->queueCount = 1;
    f32 queuePriority = 1.0f;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->pQueuePriorities = &queuePriority;
  }
  )
  //graphics and present are use the same queue
}

void device_destroy(VulkanContext *context) {
  vkDestroyDevice(context->device.logicalDevice, context->allocator);
}
#endif
