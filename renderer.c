#ifndef VULKAN_BACK_END
#define VULKAN_BACK_END

#include "vertex.c"
#include <bits/types/struct_timeval.h>
#include <fcntl.h>
#include <stdint.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_wayland.h>

#include "data-types/define.c"
#include "data-types/scratch.c"
#include "data-types/array.c"
#include "data-types/string.c"

#define VK_CHECK(expression) ASSERT((expression) == VK_SUCCESS, __FILE__, __LINE__, "Failed\n")

typedef struct {
  u32 graphicsFamilyIndex;
  u32 presentFamilyIndex;
  u32 computeFamilyIndex;
  u32 transferFamilyIndex;
} vulkanQueueFamilyInfo;

typedef struct {
  VkSwapchainKHR handle;
  VkSurfaceKHR surface;
  VkSurfaceFormatKHR format;
  u8 maxFramesInFlight;
  u8 currentFrame;

  VkExtent2D extent;

  VkImage* images;
  VkImageView* views;
} Swapchain;

typedef enum {
  INITIAL,
  RECORDING,
  EXECUTABLE,
  PENDING,
  INVALID
} CommandBufferState;

typedef struct {
  VkCommandBuffer handle;
  CommandBufferState commandBufferState;
} CommandBuffer;

typedef struct {
  VkPipeline handle; 
  VkPipelineLayout layout;

  VkShaderModule vertexModule;
  VkShaderModule fragmentModule;
} GraphicsPipeline;

static struct {
  VkAllocationCallbacks *allocator;
  VkInstance instance;
  VkDebugUtilsMessengerEXT debugMessenger;
  VkPhysicalDevice gpu;
  VkDevice device;
  vulkanQueueFamilyInfo queueFamilyInfo;

  Swapchain swapchain;
  
  VkQueue graphicsQueue;
  VkQueue presentQueue;
  VkQueue transferQueue;
  VkQueue computeQueue;

  VkCommandPool commandPool;

  VkSemaphore acquireSempahore;
  VkSemaphore submitSemaphore;
  VkFence presentFence;

  GraphicsPipeline pipeline;
  VkBuffer buffer;
} context;

static const char *const instanceExtensionNames[] = {
  VK_KHR_SURFACE_EXTENSION_NAME,
  VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,
  VK_EXT_DEBUG_UTILS_EXTENSION_NAME
};

static const char *const deviceExtensionNames[] = {
  VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

static const char *const layerNames[] = {
  "VK_LAYER_KHRONOS_validation"
};

VkBool32 debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, 
    VkDebugUtilsMessageTypeFlagBitsEXT messageTypes,
    const VkDebugUtilsMessengerCallbackDataEXT *callbackData,
    void *userData) {
  switch(messageSeverity) {
    default:
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
      ERROR("%s", callbackData->pMessage);
    break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
      printf("%s", callbackData->pMessage);
      fflush(stdout);
    break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
      printf("%s", callbackData->pMessage);
      fflush(stdout);
    break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
      printf("%s", callbackData->pMessage);
      fflush(stdout);
    break;
  }
  return VK_FALSE;
}

u32 instance_get_version() {
  u32 instanceVersion = 0;
  VkResult result = vkEnumerateInstanceVersion(&instanceVersion);
  return instanceVersion;
}

b8 instance_init(const char *applicationName) {
  VkApplicationInfo applicationInfo = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  applicationInfo.apiVersion = instance_get_version();
  applicationInfo.pApplicationName = applicationName;
  applicationInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 0);
  applicationInfo.pEngineName = "Learning Vulkan Engine";
  applicationInfo.engineVersion = VK_MAKE_VERSION(0, 0, 0);

  VkInstanceCreateInfo instanceCreateInfo = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  instanceCreateInfo.pNext = NULL;
  instanceCreateInfo.flags = 0;
  instanceCreateInfo.pApplicationInfo = &applicationInfo;
  instanceCreateInfo.enabledExtensionCount = sizeof(instanceExtensionNames)/sizeof(const char* const);
  instanceCreateInfo.ppEnabledExtensionNames = instanceExtensionNames;
  instanceCreateInfo.enabledLayerCount = sizeof(layerNames)/sizeof(const char* const);
  instanceCreateInfo.ppEnabledLayerNames = layerNames;

  VK_CHECK(vkCreateInstance(&instanceCreateInfo, context.allocator, &context.instance));

  with_scratch(scratch,
  //validation layer avaiability check
  u32 availableLayerCount = 0;
  VK_CHECK(vkEnumerateInstanceLayerProperties(&availableLayerCount, NULL));
  VkLayerProperties *availableLayers = array_arena_alloc(scratch, VkLayerProperties, availableLayerCount);
  VK_CHECK(vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers));
  
  b8 found = false;
  for(u32 i = 0; i < availableLayerCount; i++) {
    if(char_array_equals(layerNames[0], array_index(VkLayerProperties, availableLayers, i)->layerName)) {
      found = true;
      break;
    }
  }
  ASSERT(found, __FILE__, __LINE__, "Required validation layer is not found\n");
  )

  u32 logSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
   VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
   debugCreateInfo.messageSeverity = logSeverity;
   debugCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
   debugCreateInfo.pfnUserCallback = debug_callback;

   PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(context.instance, "vkCreateDebugUtilsMessengerEXT");
   ASSERT(func, __FILE__, __LINE__, "Failed to create debug messenger");
   VK_CHECK(func(context.instance, &debugCreateInfo, context.allocator, &context.debugMessenger));

  return true;
}

#include "platform/window.c"

b8 surface_create(const WindowState *windowState) {
  VkWaylandSurfaceCreateInfoKHR surfaceCreateInfo = {VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR};
  surfaceCreateInfo.surface = windowState->wayland.surface;
  surfaceCreateInfo.display = windowState->wayland.display;

  vkCreateWaylandSurfaceKHR(context.instance, &surfaceCreateInfo, context.allocator, &context.swapchain.surface);
  return true;
}

b8 physical_device_get_swapchain_support(VkPhysicalDevice gpu) {
  with_scratch(scratch,
  VkSurfaceCapabilitiesKHR surfaceCapabilities;
  VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, context.swapchain.surface, &surfaceCapabilities));

  u32 formatCount = 0;
  VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, context.swapchain.surface, &formatCount, NULL));
  VkSurfaceFormatKHR *surfaceFormats = array_arena_alloc(scratch, VkSurfaceFormatKHR, formatCount);
  VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, context.swapchain.surface, &formatCount, surfaceFormats));

  u32 presentModeCount = 0;
  vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, context.swapchain.surface, &presentModeCount, NULL);
  VkPresentModeKHR *presentModes = array_arena_alloc(scratch, VkPresentModeKHR, presentModeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, context.swapchain.surface, &presentModeCount, presentModes);
  if(formatCount == 0 || presentModeCount == 0) {
    scratch_close();
    return false;
  }
  )
  return true;
}

b8 physical_device_select() {
  with_scratch(scratch,
  VkPhysicalDevice bestGPU;
  u32 bestGPUMemory = 0;

  u32 gpuCount = 0;
  VK_CHECK(vkEnumeratePhysicalDevices(context.instance, &gpuCount, NULL));
  VkPhysicalDevice *gpus = array_arena_alloc(scratch, VkPhysicalDevice, gpuCount);
  VK_CHECK(vkEnumeratePhysicalDevices(context.instance, &gpuCount, gpus));

  for(u32 i = 0; i < gpuCount; i++) {
    VkPhysicalDevice currentGPU = *array_index(VkPhysicalDevice, gpus, i); 
    VkPhysicalDeviceProperties physicalDeviceProperties;
    VkPhysicalDeviceFeatures physicalDeviceFeature;
    vkGetPhysicalDeviceFeatures(currentGPU, &physicalDeviceFeature);
    vkGetPhysicalDeviceProperties(currentGPU, &physicalDeviceProperties);

    //The GPU is better if it is discrete by I don't have that so...
    //Requirements: has to have graphics, transfer, compute present queue family
    u32 queueFamilyPropertiesCount;
    vkGetPhysicalDeviceQueueFamilyProperties(currentGPU, &queueFamilyPropertiesCount, NULL);
    VkQueueFamilyProperties* queueFamilyProperties = array_arena_alloc(scratch, VkQueueFamilyProperties, queueFamilyPropertiesCount);
    vkGetPhysicalDeviceQueueFamilyProperties(currentGPU, &queueFamilyPropertiesCount, queueFamilyProperties);

    b8 meetsRequirement = false;
    u32 queueFamilyIndex;
    for(u32 i = 0; i < queueFamilyPropertiesCount; i++) {
      VkQueueFlags queueFlag = array_index(VkQueueFamilyProperties, queueFamilyProperties, i)->queueFlags;

      VkBool32 supportPresent = VK_FALSE;
      b8 supportSwapchain = physical_device_get_swapchain_support(currentGPU);

      VK_CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(currentGPU, i, context.swapchain.surface, &supportPresent));

      if(queueFlag & VK_QUEUE_TRANSFER_BIT &&
            queueFlag & VK_QUEUE_GRAPHICS_BIT &&
            queueFlag & VK_QUEUE_COMPUTE_BIT &&
           supportPresent) {
      meetsRequirement = true;
      queueFamilyIndex = i;
      break;
      }
    }

    if(!meetsRequirement) {
      scratch_close();
      return false;
    }
    VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;
    vkGetPhysicalDeviceMemoryProperties(currentGPU, &physicalDeviceMemoryProperties);
    u32 currentGPUMemory = 0;
    for(u32 j = 0; j < physicalDeviceMemoryProperties.memoryHeapCount; j++) {
      currentGPUMemory += physicalDeviceMemoryProperties.memoryHeaps[j].size;
    }
    if(currentGPUMemory > bestGPUMemory) {
      bestGPUMemory = currentGPUMemory;
      bestGPU = currentGPU;
      context.queueFamilyInfo.graphicsFamilyIndex = queueFamilyIndex;
      context.queueFamilyInfo.computeFamilyIndex = queueFamilyIndex;
      context.queueFamilyInfo.presentFamilyIndex = queueFamilyIndex;
      context.queueFamilyInfo.transferFamilyIndex = queueFamilyIndex;
    }
  }
  )
  context.gpu = bestGPU;
  
  //if the best gpu memory is 0 that means the there is no gpu that meets the requirments
  return (bestGPUMemory != 0);
}

b8 device_create() {
  if(!physical_device_select()) return false;
  with_scratch(scratch,
  VkDeviceQueueCreateInfo *queueCreateInfoList = array_arena_alloc(scratch, VkDeviceQueueCreateInfo, 1);
  for(u32 i = 0; i < 1; i++) {
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->queueCount = 1;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->flags = 0;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->pNext = NULL;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->queueCount = 1;
    f32 queuePriority = 1.0f;
    array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, i)->pQueuePriorities = &queuePriority;
  }
  array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, 0)->queueCount = 1;
  array_index(VkDeviceQueueCreateInfo, queueCreateInfoList, 0)->queueFamilyIndex = context.queueFamilyInfo.graphicsFamilyIndex;

  VkPhysicalDeviceDynamicRenderingFeatures dynamicRendering = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES};
  dynamicRendering.dynamicRendering = VK_TRUE;
  
  VkDeviceCreateInfo deviceCreateInfo = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; 
  deviceCreateInfo.pNext = &dynamicRendering;
  deviceCreateInfo.enabledExtensionCount = sizeof(deviceExtensionNames)/sizeof(const char* const);
  deviceCreateInfo.ppEnabledExtensionNames = deviceExtensionNames;
  deviceCreateInfo.queueCreateInfoCount = 1;
  deviceCreateInfo.pQueueCreateInfos = queueCreateInfoList;

  vkCreateDevice(context.gpu, &deviceCreateInfo, context.allocator, &context.device);
  vkGetDeviceQueue(context.device, context.queueFamilyInfo.graphicsFamilyIndex, 0, &context.graphicsQueue);
  vkGetDeviceQueue(context.device, context.queueFamilyInfo.transferFamilyIndex, 0, &context.transferQueue);
  vkGetDeviceQueue(context.device, context.queueFamilyInfo.presentFamilyIndex, 0, &context.presentQueue);
  vkGetDeviceQueue(context.device, context.queueFamilyInfo.computeFamilyIndex, 0, &context.computeQueue);
  )
  return true;
}

b8 swapchain_create(Arena *arena, u32 width, u32 height) {
  with_scratch(scratch,
  VkExtent2D swapchainExtent = {width, height};
  context.swapchain.extent = swapchainExtent;
  context.swapchain.maxFramesInFlight = 2;

  u32 formatCount;
  vkGetPhysicalDeviceSurfaceFormatsKHR(context.gpu, context.swapchain.surface, &formatCount, NULL);
  VkSurfaceFormatKHR *surfaceFormats = array_arena_alloc(scratch, VkSurfaceFormatKHR, formatCount);
  vkGetPhysicalDeviceSurfaceFormatsKHR(context.gpu, context.swapchain.surface, &formatCount, surfaceFormats);

  b8 found = false;
  for(u32 i = 0; i < formatCount; i++) {
    VkSurfaceFormatKHR format = *array_index(VkSurfaceFormatKHR, surfaceFormats, i);
    if(format.format == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      context.swapchain.format = format;
      found = true;
      break;
    }
  }
  if(!found) {
    context.swapchain.format = *array_index(VkSurfaceFormatKHR, surfaceFormats, 0);
  }

  VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
  u32 presentModeCount;
  vkGetPhysicalDeviceSurfacePresentModesKHR(context.gpu, context.swapchain.surface, &presentModeCount, NULL);
  VkPresentModeKHR *presentModes = array_arena_alloc(scratch, VkSurfaceFormatKHR, presentModeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(context.gpu, context.swapchain.surface, &presentModeCount, presentModes);

  for(u32 i = 0; i < presentModeCount; i++) {
    VkPresentModeKHR mode = *array_index(VkPresentModeKHR, presentModes, i);
    if(mode == VK_PRESENT_MODE_MAILBOX_KHR) {
      presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
      break;
    }
  }


  VkSwapchainCreateInfoKHR swapchainCreateInfo = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  swapchainCreateInfo.surface = context.swapchain.surface;
  swapchainCreateInfo.minImageCount = context.swapchain.maxFramesInFlight + 1;
  swapchainCreateInfo.imageFormat = context.swapchain.format.format;
  swapchainCreateInfo.imageColorSpace = context.swapchain.format.colorSpace;
  swapchainCreateInfo.imageExtent = context.swapchain.extent;
  swapchainCreateInfo.imageArrayLayers = 1;
  swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

  swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  swapchainCreateInfo.queueFamilyIndexCount = 0;
  swapchainCreateInfo.pQueueFamilyIndices = NULL;
  
  VkSurfaceCapabilitiesKHR capability;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(context.gpu, context.swapchain.surface, &capability);

  swapchainCreateInfo.preTransform = capability.currentTransform;
  swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  swapchainCreateInfo.presentMode = presentMode;
  swapchainCreateInfo.clipped = VK_TRUE;
  swapchainCreateInfo.oldSwapchain = NULL;

  VK_CHECK(vkCreateSwapchainKHR(context.device, &swapchainCreateInfo, context.allocator, &context.swapchain.handle));

  context.swapchain.currentFrame = 0;
  //images
  
  if(arena) {

    u32 imageCount;
    VK_CHECK(vkGetSwapchainImagesKHR(context.device, context.swapchain.handle, &imageCount, NULL));
    context.swapchain.images = array_arena_alloc(arena, VkImage, imageCount);
    context.swapchain.views = array_arena_alloc(arena, VkImageView, imageCount);
    VK_CHECK(vkGetSwapchainImagesKHR(context.device, context.swapchain.handle, &imageCount, context.swapchain.images));

    //views
    for(u32 i = 0; i < imageCount; i++) {
      VkImageViewCreateInfo viewInfo = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
      viewInfo.image = *array_index(VkImage, context.swapchain.images, i);
      viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
      viewInfo.format = context.swapchain.format.format;
      viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      viewInfo.subresourceRange.baseMipLevel = 0;
      viewInfo.subresourceRange.levelCount = 1;
      viewInfo.subresourceRange.baseArrayLayer = 0;
      viewInfo.subresourceRange.layerCount = 1;

      VK_CHECK(vkCreateImageView(context.device, &viewInfo, context.allocator, array_index(VkImageView, context.swapchain.views, i)));
    }
  }
  
  //depth buffer

  )
  return true;
}

b8 swapchain_recreate(u32 width, u32 height) {
  vkDestroySwapchainKHR(context.device, context.swapchain.handle, context.allocator);
  swapchain_create(NULL, width, height);
  return true;
}

u32 swapchain_acquire_next_image_index(u64 timeoutNs, VkSemaphore imageAvailableSemaphore, VkFence fence) {
  u32 imageIndex;
  VK_CHECK(vkAcquireNextImageKHR(context.device, context.swapchain.handle, timeoutNs, imageAvailableSemaphore, fence, &imageIndex));
  return imageIndex;
}

void swapchain_present(VkSemaphore renderCompleteSemaphore, u32 presentImageIndex) {
  VkPresentInfoKHR presentInfo = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = &renderCompleteSemaphore;
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &context.swapchain.handle;
  presentInfo.pImageIndices = &presentImageIndex;
  presentInfo.pResults = NULL;

  VK_CHECK(vkQueuePresentKHR(context.presentQueue, &presentInfo));
} 

//temp
b8 buffer_create() {
  VkBufferCreateInfo bufferCreateInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bufferCreateInfo.flags = 0;
  bufferCreateInfo.size = sizeof(triangleData);
  bufferCreateInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
  bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  vkCreateBuffer(context.device, &bufferCreateInfo, context.allocator, &context.buffer);
  return true;
}

VkCommandBuffer command_buffer_alloc() {
  VkCommandBufferAllocateInfo commandBufferAllocInfo = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  commandBufferAllocInfo.commandPool = context.commandPool;
  commandBufferAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  commandBufferAllocInfo.commandBufferCount = 1;
  commandBufferAllocInfo.pNext = NULL;

  VkCommandBuffer commandBuffer;
  vkAllocateCommandBuffers(context.device, &commandBufferAllocInfo, &commandBuffer);
  return commandBuffer;
}

void command_buffer_free(VkCommandBuffer *commandBuffer) {
  vkFreeCommandBuffers(context.device, context.commandPool, 1, commandBuffer);
}

void command_buffer_begin(VkCommandBuffer *commandBuffer) {
  VkCommandBufferBeginInfo beginInfo = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VK_CHECK(vkBeginCommandBuffer(*commandBuffer, &beginInfo));
}

void command_buffer_end(VkCommandBuffer *commandBuffer) {
  VK_CHECK(vkEndCommandBuffer(*commandBuffer));
}

b8 command_pool_create() {
  VkCommandPoolCreateInfo poolCreateInfo = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolCreateInfo.queueFamilyIndex = context.queueFamilyInfo.graphicsFamilyIndex;
  vkCreateCommandPool(context.device, &poolCreateInfo, context.allocator, &context.commandPool);
  return true;
}

VkSemaphore semaphore_create() {
  VkSemaphore semaphore;
  VkSemaphoreCreateInfo createInfo = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  VK_CHECK(vkCreateSemaphore(context.device, &createInfo, context.allocator, &semaphore));
  return semaphore;
}

VkFence fence_create() {
  VkFence fence;
  VkFenceCreateInfo createInfo = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
  VK_CHECK(vkCreateFence(context.device, &createInfo, context.allocator, &fence));
  return fence;
}

void transition_image_to_color_attachment(VkCommandBuffer cmd, VkImage image) {
  VkImageMemoryBarrier barrier = {0};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;

  barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  barrier.srcAccessMask = 0;
  barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

  barrier.image = image;
  barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;

  vkCmdPipelineBarrier(
      cmd,
      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,        // srcStage
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, // dstStage
      0,
      0, NULL,
      0, NULL,
      1, &barrier
  );
}

void transition_image_to_present(VkCommandBuffer cmd, VkImage image) {
  VkImageMemoryBarrier barrier = {0};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;

  barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  barrier.dstAccessMask = 0;

  barrier.image = image;
  barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;

  vkCmdPipelineBarrier(
      cmd,
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, // srcStage
      VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,          // dstStage
      0,
      0, NULL,
      0, NULL,
      1, &barrier
  );
}

const char *file_read(Arena *arena, const char *fileName) {
  FILE* file = fopen(fileName, "rb");
  ASSERT(file, __FILE__, __LINE__, "File called: %s doesn't exist", fileName);

  fseek(file, 0, SEEK_END);
  u32 length = ftell(file);
  fseek(file, 0, SEEK_SET);

  char* result = string_create(arena, length);
  fread(result, sizeof(char), length, file);
  result[length] = 0; 

  fclose(file);
  return result;
}

b8 vert_shader_module_create(const char* code) {
  VkShaderModuleCreateInfo shaderModuleCreateInfo = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  shaderModuleCreateInfo.codeSize = string_length(code);
  shaderModuleCreateInfo.pCode = (u32*)code;
  shaderModuleCreateInfo.flags = 0;

  vkCreateShaderModule(context.device, &shaderModuleCreateInfo, context.allocator, &context.pipeline.vertexModule);
  return true;
}
b8 frag_shader_module_create(const char* code) {
  VkShaderModuleCreateInfo shaderModuleCreateInfo = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  shaderModuleCreateInfo.codeSize = string_length(code);
  shaderModuleCreateInfo.pCode = (u32*)code;
  shaderModuleCreateInfo.flags = 0;

  vkCreateShaderModule(context.device, &shaderModuleCreateInfo, context.allocator, &context.pipeline.fragmentModule);
  return true;
}

b8 graphics_pipeline_create(const char* vertexShaderFilePath, const char* fragmentShaderFilePath) {
  VkPipelineShaderStageCreateInfo vertexShaderStage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
  vertexShaderStage.flags = 0;
  vertexShaderStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vertexShaderStage.pName = "main";
  VkPipelineShaderStageCreateInfo fragmentShaderStage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
  fragmentShaderStage.flags = 0;
  fragmentShaderStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fragmentShaderStage.pName = "main";
  with_scratch(scratch,
  //shader stages
  vert_shader_module_create(file_read(scratch, vertexShaderFilePath));
  frag_shader_module_create(file_read(scratch, fragmentShaderFilePath));
  vertexShaderStage.module = context.pipeline.vertexModule;
  fragmentShaderStage.module = context.pipeline.fragmentModule;
  VkPipelineShaderStageCreateInfo shaderStages[2] = {vertexShaderStage, fragmentShaderStage};

  VkDynamicState dynamicStateList[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dynamicStateCreateInfo.dynamicStateCount = 2;
  dynamicStateCreateInfo.pDynamicStates = dynamicStateList;
  dynamicStateCreateInfo.flags = 0;

  VkVertexInputAttributeDescription *attributes = attribute_description_get(scratch);
  VkVertexInputBindingDescription bindingDescription = binding_description_get();

  VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; 
  /*
  vertexInputStateCreateInfo.flags = 0;
  vertexInputStateCreateInfo.vertexBindingDescriptionCount = 1;
  vertexInputStateCreateInfo.pVertexBindingDescriptions = &bindingDescription;
  vertexInputStateCreateInfo.vertexAttributeDescriptionCount = array_length(attributes);
  vertexInputStateCreateInfo.pVertexAttributeDescriptions = attributes;
  */

  VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  inputAssemblyStateCreateInfo.flags = 0;
  inputAssemblyStateCreateInfo.primitiveRestartEnable = VK_FALSE;
  inputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

  VkViewport viewport = {0, 0, context.swapchain.extent.width, context.swapchain.extent.height, 0.0f, 1.0f};
  VkRect2D scissor = {.offset={0,0}, .extent=context.swapchain.extent};
  VkPipelineViewportStateCreateInfo viewportStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  viewportStateCreateInfo.flags = 0;
  viewportStateCreateInfo.viewportCount = 1;
  viewportStateCreateInfo.pViewports = &viewport;
  viewportStateCreateInfo.scissorCount = 1;
  viewportStateCreateInfo.pScissors = &scissor;

  VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rasterizationStateCreateInfo.flags = 0;
  rasterizationStateCreateInfo.cullMode = VK_CULL_MODE_FRONT_BIT;
  rasterizationStateCreateInfo.rasterizerDiscardEnable = VK_FALSE;
  rasterizationStateCreateInfo.depthClampEnable = VK_FALSE;
  rasterizationStateCreateInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
  rasterizationStateCreateInfo.depthBiasEnable = VK_FALSE;
  rasterizationStateCreateInfo.depthBiasSlopeFactor = 1.0f;
  rasterizationStateCreateInfo.lineWidth = 1.0f;

  VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  multisampleStateCreateInfo.flags = 0;
  multisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  multisampleStateCreateInfo.sampleShadingEnable = VK_FALSE;
  )

  //depth testing

  VkPipelineColorBlendAttachmentState colorBlendAttachmentState;
  colorBlendAttachmentState.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  colorBlendAttachmentState.blendEnable = VK_FALSE;

  VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  colorBlendStateCreateInfo.flags = 0;
  colorBlendStateCreateInfo.logicOpEnable = VK_FALSE;
  colorBlendStateCreateInfo.logicOp = VK_LOGIC_OP_COPY;
  colorBlendStateCreateInfo.attachmentCount = 1;
  colorBlendStateCreateInfo.pAttachments = &colorBlendAttachmentState;

  VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pipelineLayoutCreateInfo.flags = 0;
  pipelineLayoutCreateInfo.setLayoutCount = 0;
  pipelineLayoutCreateInfo.pSetLayouts = VK_NULL_HANDLE;
  VK_CHECK(vkCreatePipelineLayout(context.device, &pipelineLayoutCreateInfo, context.allocator, &context.pipeline.layout));

  VkPipelineRenderingCreateInfo renderingCreateInfo = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  renderingCreateInfo.colorAttachmentCount = 1;
  renderingCreateInfo.pColorAttachmentFormats = &context.swapchain.format.format;

  VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  graphicsPipelineCreateInfo.pNext = &renderingCreateInfo;
  graphicsPipelineCreateInfo.flags = 0;
  graphicsPipelineCreateInfo.layout = VK_NULL_HANDLE;
  graphicsPipelineCreateInfo.stageCount = 2;
  graphicsPipelineCreateInfo.pStages = shaderStages;
  graphicsPipelineCreateInfo.pVertexInputState = &vertexInputStateCreateInfo;
  graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssemblyStateCreateInfo;
  graphicsPipelineCreateInfo.pDepthStencilState = VK_NULL_HANDLE;
  graphicsPipelineCreateInfo.pViewportState = &viewportStateCreateInfo;
  graphicsPipelineCreateInfo.pRasterizationState = &rasterizationStateCreateInfo;
  graphicsPipelineCreateInfo.pMultisampleState = &multisampleStateCreateInfo;
  graphicsPipelineCreateInfo.pColorBlendState = &colorBlendStateCreateInfo;
  graphicsPipelineCreateInfo.pDynamicState = &dynamicStateCreateInfo;
  graphicsPipelineCreateInfo.layout = context.pipeline.layout;

  VK_CHECK(vkCreateGraphicsPipelines(context.device, VK_NULL_HANDLE, 1, &graphicsPipelineCreateInfo, context.allocator, &context.pipeline.handle));
  return true;
}
//temp
#include <time.h>
#include <sys/time.h>
#include <math.h>

#define TAU 6.283185307179586 
VkClearColorValue color_get() {
  struct timeval time;
  gettimeofday(&time, NULL);
  float sec = (float)time.tv_usec * 0.000001;
  return (VkClearColorValue){0.5f + 0.5f*cos(TAU*sec), 0.0f, 1.0f, 1.0f};
}


b8 render() {
  u32 imageIndex;
  VK_CHECK(vkAcquireNextImageKHR(context.device, context.swapchain.handle, INT_FAST64_MAX, context.acquireSempahore, 0, &imageIndex));

  VkCommandBuffer cmd = command_buffer_alloc();
  command_buffer_begin(&cmd);

  {
    VkClearValue clearColor = {.color=color_get()};
    VkRenderingAttachmentInfo colorAttachment = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colorAttachment.imageView = *array_index(VkImageView, context.swapchain.views, imageIndex);
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL_KHR;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue = clearColor;
    
    VkRenderingInfo renderingInfo = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderingInfo.renderArea = (VkRect2D){.offset={0,0}, .extent=context.swapchain.extent};
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &colorAttachment;

    transition_image_to_color_attachment(cmd, *array_index(VkImage, context.swapchain.images, imageIndex));
    vkCmdBeginRendering(cmd, &renderingInfo);
    {
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, context.pipeline.handle);
      
      VkViewport viewport = {0, 0, context.swapchain.extent.width, context.swapchain.extent.height, 0.0f, 1.0f};
      VkRect2D scissor = {.offset={0,0}, .extent=context.swapchain.extent};
      vkCmdSetViewport(cmd, 0, 1, &viewport);
      vkCmdSetScissor(cmd, 0, 1, &scissor);
      vkCmdDraw(cmd, 3, 1, 0, 0);
    }
    vkCmdEndRendering(cmd);
    transition_image_to_present(cmd, *array_index(VkImage, context.swapchain.images, imageIndex));
  }
  command_buffer_end(&cmd);

  VkPipelineStageFlags stageFlags = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSubmitInfo submitInfo = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &cmd;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &context.submitSemaphore;
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &context.acquireSempahore;
  submitInfo.pWaitDstStageMask = &stageFlags;
  
  VK_CHECK(vkQueueSubmit(context.graphicsQueue, 1, &submitInfo, 0));

  VkPresentInfoKHR presentInfo = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &context.swapchain.handle;
  presentInfo.pImageIndices = &imageIndex;
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = &context.submitSemaphore;
  vkQueuePresentKHR(context.presentQueue, &presentInfo);
  vkDeviceWaitIdle(context.device);

  command_buffer_free(&cmd);
  
  return true;
}

b8 renderer_init(Arena *arena, const WindowState *windowState, const char *applicationName) {
  b8 status = true;
  context.allocator = NULL;

  status = status && instance_init(applicationName);
  status = status && surface_create(windowState);
  status = status && physical_device_select();
  status = status && device_create();
  status = status && swapchain_create(arena, windowState->width, windowState->height);
  status = status && command_pool_create();
  status = status && graphics_pipeline_create("shaders/testVert.spv", "shaders/testFrag.spv");
  context.submitSemaphore = semaphore_create();
  context.acquireSempahore = semaphore_create();
  context.presentFence = fence_create();
  return status;
}

void vkDestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger, const VkAllocationCallbacks* pAllocator) {
    PFN_vkDestroyDebugUtilsMessengerEXT func =
        (PFN_vkDestroyDebugUtilsMessengerEXT)
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != NULL) {
        func(instance, messenger, pAllocator);
    }
}

void renderer_shutdown() {
  vkDestroyPipelineLayout(context.device, context.pipeline.layout, context.allocator);
  vkDestroyPipeline(context.device, context.pipeline.handle, context.allocator);
  vkDestroyShaderModule(context.device, context.pipeline.vertexModule, context.allocator);
  vkDestroyShaderModule(context.device, context.pipeline.fragmentModule, context.allocator);

  for(u32 i = 0; i < array_length(context.swapchain.views); i++) {
    vkDestroyImageView(context.device, *array_index(VkImageView, context.swapchain.views, i), context.allocator);
  }

  vkDestroySemaphore(context.device, context.submitSemaphore, context.allocator);
  vkDestroySemaphore(context.device, context.acquireSempahore, context.allocator);
  vkDestroyFence(context.device, context.presentFence, context.allocator);
  vkDestroyCommandPool(context.device, context.commandPool, context.allocator);
  vkDestroySwapchainKHR(context.device, context.swapchain.handle, context.allocator);
  vkDestroySurfaceKHR(context.instance, context.swapchain.surface, context.allocator);
  vkDestroyDevice(context.device, context.allocator);
  vkDestroyDebugUtilsMessengerEXT(context.instance, context.debugMessenger, context.allocator);
  vkDestroyInstance(context.instance, context.allocator);
}

void renderer_resize(u16 newWidth, u16 newHeight) {

}

void renderer_begin_frame() {
  
}

#endif
