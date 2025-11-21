#ifndef VERTEX_IMPL
#define VERTEX_IMPL

#include "math.c"
#include "data_types/arena.c"
#include "data_types/array.c"
#include <vulkan/vulkan_core.h>

typedef struct {
  vec2 pos;
  vec3 color;
} Vertex;

const Vertex triangleData[3] = {
  {.pos={0.0f, -0.5f}, .color={1.0f, 0.0f, 0.0f}},
  {.pos={-0.5f, 0.5f}, .color={0.0f, 1.0f, 0.0f}},
  {.pos={0.5f, 0.5f},  .color={0.0f, 0.0f, 1.0f}}
};


static VkVertexInputBindingDescription binding_description_get() {
  return (VkVertexInputBindingDescription) {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
}

static VkVertexInputAttributeDescription* attribute_description_get(Arena *arena) {
  VkVertexInputAttributeDescription* attributes = array_arena_alloc(arena, VkVertexInputAttributeDescription, 2);
  *array_index(VkVertexInputAttributeDescription, attributes, 0) = (VkVertexInputAttributeDescription){0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, pos)};
  *array_index(VkVertexInputAttributeDescription, attributes, 1) = (VkVertexInputAttributeDescription){1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)}; 
  return attributes;
}

#endif
