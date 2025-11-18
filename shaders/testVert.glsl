#version 450

vec2 positions[3] = {
  vec2(0.0, -0.5),
  vec2(-0.5, 0.5),
  vec2(0.5, 0.5),
};

vec3 colors[3] = {
  vec3(1.0, 0.0, 0.0),
  vec3(0.0, 1.0, 0.0),
  vec3(0.0, 0.0, 1.0)
};

layout(set=0, binding=0, std430) buffer InputData {
  vec2 position;
  vec3 color;
} inputData;

layout(location=0) out vec3 outColor;

void main() {
  gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
  outColor = colors[gl_VertexIndex];
}
