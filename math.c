#ifndef MATH_IMPL
#define MATH_IMPL

typedef struct {
  float x;
  float y;
} vec2;

typedef struct {
  union {
    float x;
    float r;
  };
  union {
    float y;
    float g;
  };
  union {
    float z;
    float b;
  };
} vec3;

typedef struct {
  union {
    float x;
    float r;
  };
  union {
    float y;
    float g;
  };
  union {
    float z;
    float b;
  };
  union {
    float w;
    float a;
  };
} vec4;

#endif
