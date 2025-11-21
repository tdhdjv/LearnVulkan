#ifndef ARRAY_IMPL
#define ARRAY_IMPL

#include "../define.c"

typedef struct {
  u32 stride;
  u32 length;
} ArrayHeader;

#define ARRAY_HEADER_SIZE sizeof(ArrayHeader)

void* _array_create(u32 stride, u32 length, void* data) {
  ArrayHeader* header = data;
  header->stride = stride;
  header->length = length;
  return (void*)(data + ARRAY_HEADER_SIZE);
}

void* _array_index(void* array, u32 index, const char* file, const u32 line) {
  ArrayHeader* header = array - ARRAY_HEADER_SIZE;
  ASSERT(index < header->length, file, line, "Index Out of Bounds(index: %u, length: %u)\n", index, header->length); 
  return array + header->stride*index;
}

u32 array_length(const void* array) {
  const ArrayHeader* header = array - ARRAY_HEADER_SIZE;
  return header->length; 
}

#include "arena.c"
#define array_arena_alloc(arena, type, length) _array_create(sizeof(type), length, arena_alloc(arena, sizeof(type)*length + ARRAY_HEADER_SIZE))
#define array_index(type, array, index) ((type*)_array_index(array, index, __FILE__, __LINE__))

#endif
