#ifndef ARENA_HEADER
#define ARENA_HEADER

#include "../define.c"

#ifndef DEFAULT_ALIGNMENT
#define DEFAULT_ALIGNMENT (2 * sizeof(void*))
#endif //DEFAULT_ALIGNMENT

#define ARENA_IS_POWER_OF_TWO(n) (((n) != 0) && (((n) & (n - 1)) == 0))

typedef struct Arena Arena;

struct Arena {
  char *data;
  u64 offset;
  u64 capacity;
};

u64 _arena_align_forward(u64 ptr, u64 alignment) {
  u64 offset = ptr % alignment;
  u64 offset_comp = (alignment - offset) % alignment;

  return ptr + offset_comp;
}

void* _arena_alloc_align(Arena* arena, u64 n, u8 alignment, const char* file, const u32 line) {
  ASSERT(ARENA_IS_POWER_OF_TWO(alignment), file, line, "Expected Aligment of arena to be a power of 2\n");
  u64 ptr = (u64)arena->data + arena->offset;
  u64 aligned_ptr = _arena_align_forward(ptr, alignment);

  ASSERT(aligned_ptr < (u64)arena->data + arena->capacity, file, line, "Arena out of memory\n");

  arena->offset = aligned_ptr - (u64)arena->data + n;
  char* result = (char *)aligned_ptr;

  return result;
}

void* _arena_alloc(Arena* arena, u64 n, const char* file, const u32 line) {
  u64 alignment = DEFAULT_ALIGNMENT;
  return _arena_alloc_align(arena, n, alignment, file, line);
}

#define arena_alloc(arena, size) _arena_alloc(arena, size, __FILE__, __LINE__)
#define arena_create(cap) (Arena){.data=malloc(cap), .offset=0, .capacity=cap}
#define areana_clear(arena) arena->offset = 0;
#define arena_alloc_array(arena, type, n) _arena_alloc(arena, sizeof(type) * n, __FILE__, __LINE__)
#define arena_alloc_struct(arena, type) _arena_alloc(arena, sizeof(type), __FILE__, __LINE__)
#define arena_destroy(arena) free((arena)->data)
#endif

