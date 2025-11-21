#ifndef VULKAN_TYPE_IMPL
#define VULKAN_TYPE_IMPL

#define DEBUG

#include "../define.c"
#include <vulkan/vulkan_core.h>

#ifdef DEBUG
#define VK_CHECK(expr) ASSERT(expr == VK_SUCCESS, __FILE__, __LINE__, "Vulkan Fail\n"); 
#else
#define VK_CHECK(expr) if(expr != VK_SUCCESS) return false
#endif
typedef struct {
  VkSurfaceCapabilitiesKHR capabilities;
  //array
  VkSurfaceFormatKHR *formats;
  //array
  VkPresentModeKHR *presentModes;
} VulkanSwapchainSupportInfo;

typedef struct {
  VkPhysicalDevice physicalDevice;
  VkDevice logicalDevice;

  VkPhysicalDeviceProperties properties;
  VkPhysicalDeviceFeatures features;
  VkPhysicalDeviceMemoryProperties memory; 

  VulkanSwapchainSupportInfo swapchainSupport;
  
  u32 graphicsQueueIndex;
  u32 presentQueueIndex;
  u32 transferQueueIndex;
  u32 computeQueueindex;

  VkQueue graphicsQueue;
  VkQueue presentQueue;
  VkQueue transferQueue;
  VkQueue computeQueue;

  VkCommandPool graphicsCommandPool;
  VkFormat depthFormat;
} VulkanDevice;

typedef struct {
  VkImage handle;
  VkDeviceMemory memory;
  VkImageView view;
  u32 width, height;
} VulkanImage;

typedef struct {
  VkSwapchainKHR handle;
  VkSurfaceFormatKHR imageFormat;

  u32 maxFramesInFlight;

  //array
  VkImage *images;
  //array
  VkImageView *views;

  VulkanImage depthAttachment;
} VulkanSwapchain;

typedef enum {
  COMMAND_BUFFER_STATE_INTIAL,
  COMMAND_BUFFER_STATE_RECORDING,
  COMMAND_BUFFER_STATE_EXECUTABLE,
  COMMAND_BUFFER_STATE_PENDING,
  COMMAND_BUFFER_STATE_INVALID
} VulkanCommandBufferState;

typedef struct {
  VkCommandBuffer handle;
  VulkanCommandBufferState state;
} VulkanCommandBuffer;

typedef struct {
  VkFence handle;
  b8 isSignaled;
} VulkanFence;

typedef struct {
  VkAllocationCallbacks *allocator;
  VkInstance instance;
  VkSurfaceKHR surface;
  u32 surfaceWidth, surfaceHeight;
#ifdef DEBUG
  VkDebugUtilsMessengerEXT debugMessenger;
#endif
  VulkanDevice device;
  VulkanSwapchain swapchain;

  //darray
  VulkanCommandBuffer *graphicsCommandBuffers;

  //darray
  VkSemaphore *imageAvaiableSempahores;
  //darray
  VkSemaphore *queuCompleteSemphores;

  //array
  VulkanFence *inFlightFences;

  //VulkanFence **imagesInFlight;

  u32 imageIndex;
  u32 currentFrame;

  b8 recreateSwapchain;

} VulkanContext;

#endif
