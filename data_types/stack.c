#ifndef STACK_IMPL
#define STACK_IMPL

#include "../define.c"
#include <memory.h>

typedef struct {
  u32 stride;
  u32 capacity;
  u32 length;
  void* data;
} Stack;

#define stack_create(type, cap) (Stack){.stride=sizeof(type), .length=0, .capacity=cap, .data=malloc(sizeof(type)*cap)}
#define stack_push(type, stack, value) {\
  type valuePtr[1] = {value};\
  _stack_push(stack, valuePtr, __FILE__, __LINE__);\
}
#define stack_pop(type, stack) (*(type*)_stack_pop(stack, __FILE__, __LINE__))

void _stack_grow(Stack* stack, u32 newCapacity, const char* file, const u32 line) {
  void* newData = realloc(stack->data, newCapacity * stack->stride);
  ASSERT(newData, file, line, "Failed to grow dynamic array\n");
  stack->data = newData;
  stack->capacity = newCapacity;
}

void _stack_push(Stack* stack, void* value, const char* file, const u32 line) {
  stack->length++;
  if(stack->length > stack->capacity) {
    _stack_grow(stack, stack->capacity*2, file, line);
  }
  memcpy(stack->data + stack->stride*(stack->length-1), value, stack->stride);
}

void* _stack_pop(Stack* stack, const char* file, const u32 line) {
  stack->length--;
  return stack->data + stack->stride*(stack->length);
}

void stack_destroy(Stack* stack) {
  free(stack->data);
}
#endif

