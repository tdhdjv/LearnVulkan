#ifndef DYNAMIC_ARRAY_IMPL
#define DYNAMIC_ARRAY_IMPL

#include "../define.c"
#include <memory.h>

typedef struct {
  u32 stride;
  u32 length;
  u32 capacity;
} DynamicArrayHeader;

#define DYNAMIC_ARRAY_HEADER_SIZE sizeof(DynamicArrayHeader)
#define DYNAMIC_ARRAY_GROW_FACTOR 2

void* _dynamic_array_create(u32 stride, u32 capacity) {
  DynamicArrayHeader* header = malloc(DYNAMIC_ARRAY_HEADER_SIZE + stride*capacity);
  header->stride = stride;
  header->length = 0;
  header->capacity = capacity;
  void* array = (void*)((char*)header + DYNAMIC_ARRAY_HEADER_SIZE);
  return array;
}

void _dynamic_array_grow(void** dynamicArray, u32 newCapacity, const char* file, const u32 line) {
  DynamicArrayHeader* previousHeader = *dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  DynamicArrayHeader* newHeader = realloc(previousHeader, DYNAMIC_ARRAY_HEADER_SIZE + previousHeader->stride*newCapacity);
  ASSERT(newHeader, file, line, "Failed to allocate\n");
  newHeader->capacity = newCapacity;
  void* array = (void*)((char*)newHeader + DYNAMIC_ARRAY_HEADER_SIZE);
  *dynamicArray = array;
}

void _dynamic_array_append(void** dynamicArray, void* value, const char* file, const u32 line) {
  u32 length;
  u32 stride;
  DynamicArrayHeader* header = *dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  header->length++;
  length = header->length;
  stride = header->stride;
  if(header->length >= header->capacity) {
    _dynamic_array_grow(dynamicArray, header->capacity*DYNAMIC_ARRAY_GROW_FACTOR, file, line);
  }
  memcpy((*dynamicArray) + stride*(length-1), value, stride);
}

void _dynamic_array_pop(void* dynamicArray, void* dest) {
  DynamicArrayHeader* header = dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  header->length--;
  if(dest) memcpy(dest, dynamicArray + header->length*header->stride, header->stride);
}

void _dynamic_array_insert(void** dynamicArray, void* value, u32 index, const char* file, const u32 line) {
  u32 length;
  u32 stride;
  DynamicArrayHeader* header = *dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  ASSERT(index <= header->length, file, line, "Index Out of Bounds\n Cannot insert at: %u for a dynamicArray with length: %u\n", index, header->length);

  header->length++;
  length = header->length;
  stride = header->stride;
  if(header->length >= header->capacity) {
    _dynamic_array_grow(dynamicArray, header->capacity*DYNAMIC_ARRAY_GROW_FACTOR, file, line);
  }
  memmove((*dynamicArray) + stride*(index+1), (*dynamicArray) + stride*index, (length-index)*stride);
  memcpy((*dynamicArray) + stride*index, value, stride);
}

void _dynamic_array_remove(void* dynamicArray, u32 index, void* dest, const char* file, const u32 line) {
  DynamicArrayHeader* header = dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  header->length--;
  ASSERT(index < header->length, file, line, "Index Out of Bounds\n Cannot remove at: %u for a dynamicArray with length: %u\n", index, header->length);
  if(dest) memcpy(dest, dynamicArray + header->stride*index, header->stride);
  memmove(dynamicArray + header->stride*index, dynamicArray + header->stride*(index+1), header->stride*(header->length-index));
}

void* _dynamic_array_index(void* dynamicArray, u32 index, const char* file, const u32 line) {
  DynamicArrayHeader* header = dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  ASSERT(index < header->length, file, line, "Index Out of Bounds\n Cannot index: %u for dynamicArray with length: %u\n", index, header->length);
  return dynamicArray + header->stride*index;
}

u32 dynamic_array_length(const void* dynamicArray) {
  const DynamicArrayHeader* header = dynamicArray - DYNAMIC_ARRAY_HEADER_SIZE;
  return header->length;
}

#define dynamic_array_create(type, capacity) _dynamic_array_create(sizeof(type), capacity) 
#define dynamic_array_append(type, dynamicArray, value) {\
  type valuePtr[1] = {value};\
  _dynamic_array_append((void**)(dynamicArray), valuePtr, __FILE__, __LINE__);\
}
#define dynamic_array_pop(dynamicArray, dest) _dynamic_array_pop(dynamicArray, dest)
#define dynamic_array_insert(type, dynamicArray, value, index) {\
  type valuePtr[1] = {value};\
  _dynamic_array_insert((void**)(dynamicArray), valuePtr, index, __FILE__, __LINE__);\
} 
#define dynamic_array_remove(dynamicArray, index, dest) _dynamic_array_remove(dynamicArray, index, dest, __FILE__, __LINE__)
#define dynamic_array_index(type, dynamicArray, index) (type*)_dynamic_array_index(dynamicArray, index, __FILE__, __LINE__)
#define dynamic_array_destroy(dynamicArray) free(((void*)dynamicArray) - DYNAMIC_ARRAY_HEADER_SIZE)

#endif
