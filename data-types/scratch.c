#ifndef SCRATCH_IMPL
#define SCRATCH_IMPL

#include "arena.c"
#include "stack.c"

#define _scratch_SCRATCH_SIZE 1<<30

static Arena _scratch_arena = {0};
static Stack _scratch_offsetStack = {0};

#define with_scratch(scratchVariableName, ...) \
  if(_scratch_arena.capacity == 0) {\
    _scratch_arena = arena_create(_scratch_SCRATCH_SIZE);\
    _scratch_offsetStack = stack_create(u32, 1);\
  }\
  Arena* scratchVariableName = &_scratch_arena;\
  stack_push(u32, &_scratch_offsetStack, scratchVariableName->offset);\
  __VA_ARGS__\
  _scratch_arena.offset = stack_pop(u32, &_scratch_offsetStack);

#define scratch_close() _scratch_arena.offset = stack_pop(u32, &_scratch_offsetStack)

#define scratch_free() {\
  arena_destroy(&_scratch_arena);\
  stack_destroy(&_scratch_offsetStack);\
}

#endif

