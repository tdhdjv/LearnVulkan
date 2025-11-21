#ifndef QUEUE_IMPL
#define QUEUE_IMPL

#include "../define.c"
#include <string.h>
typedef struct {
  u32 stride;
  u32 capacity;
  u32 start;
  u32 length;
  void* data;
} Queue;


void _queue_grow(Queue* queue, u32 newCapacity, const char* file, const u32 line) {
  void* newData = realloc(queue->data, newCapacity*queue->stride);
  ASSERT(newData, file, line, "Failed to alloc queue memory\n");
  queue->data = newData;
  u32 end = (queue->start + queue->length) % queue->capacity;
  if(end < queue->start) {
    memmove(queue->data + queue->stride*queue->capacity, queue->data, queue->stride * (end+1));
  }
  queue->capacity = newCapacity;
}

void _queue_pop(Queue* queue, void* dest, const char* file, const u32 line) {
  ASSERT(queue->length, file, line, "Cannot pop an empty queue");
  queue->length--;
  memcpy(dest, queue->data + queue->start, queue->stride);
  queue->start = (queue->start + 1) % queue->capacity;
}

void _queue_push(Queue* queue, void* value, const char* file, const u32 line) {
  if(queue->length >= queue->capacity) {
    _queue_grow(queue, queue->capacity*2, file, line);
  }
  u32 end = queue->start + queue->length;
  end %= queue->capacity;
  memcpy(queue->data + queue->stride*end, value, queue->stride);
  queue->length++;
}

#define queue_create(type, cap) (Queue){.stride=sizeof(type), .capacity=cap, .start=0, .length=0, .data=malloc(cap*sizeof(type))}
#define queue_pop(queue, dest) _queue_pop(queue, dest, __FILE__, __LINE__)
#define queue_push(type, queue, value) {\
  type valuePtr[1] = {value};\
  _queue_push(queue, valuePtr, __FILE__, __LINE__);\
}
#define queue_destroy(queue) free((queue)->data) 

#endif
