#ifndef DEFINE_IMPL
#define DEFINE_IMPL

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef char i8;
typedef short i16;
typedef int i32;
typedef long long i64;

typedef float f32;
typedef double f64;

typedef int b32;
typedef char b8;

#define STATIC_ASSERT(condition, message) _Static_assert(condition, message)

#ifdef NO_ERROR

#define ASSERT(condition, file, line, ...)
#define RAISE(file, line, ...) 
#define ERROR(...)

#else

#include <stdlib.h>
#include <stdio.h>

#define ASSERT(condition, file, line, ...)\
  if(!(condition)) {\
    fprintf(stderr, __VA_ARGS__);\
    fprintf(stderr, "Error at file: %s, line: %d\n", file, line);\
    fflush(stderr);\
    abort();\
  }
            
#define RAISE(file, line, ...) \
  fprintf(stderr, __VA_ARGS__);\
  fprintf(stderr, "Error at file: %s, line: %d\n", file, line);\
  fflush(stderr);\
  abort()

#define ERROR(...) \
  fprintf(stderr, __VA_ARGS__);\
  fflush(stderr);\
  abort()

#endif

STATIC_ASSERT(sizeof(u8) == 1, "Expected u8 to be 1 byte.");
STATIC_ASSERT(sizeof(u16) == 2, "Expected u16 to be 2 byte.");
STATIC_ASSERT(sizeof(u32) == 4, "Expected u32 to be 4 byte.");
STATIC_ASSERT(sizeof(u64) == 8, "Expected u64 to be 8 byte.");

STATIC_ASSERT(sizeof(i8) == 1, "Expected i8 to be 1 byte.");
STATIC_ASSERT(sizeof(i16) == 2, "Expected i16 to be 2 byte.");
STATIC_ASSERT(sizeof(i32) == 4, "Expected i32 to be 4 byte.");
STATIC_ASSERT(sizeof(i64) == 8, "Expected i64 to be 8 byte.");

STATIC_ASSERT(sizeof(f32) == 4, "Expected f32 to be 4 byte.");
STATIC_ASSERT(sizeof(f64) == 8, "Expected f32 to be 8 byte.");

STATIC_ASSERT(sizeof(b8) == 1, "Expected b8 to be 1 byte.");
STATIC_ASSERT(sizeof(b32) == 4, "Expected b32 to be 4 byte.");

#define true 1
#define false 0

#define equals(a, b) ((a)==(b))

#endif


