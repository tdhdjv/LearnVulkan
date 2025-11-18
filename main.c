#define _POSIX_C_SOURCE 200112L
#include "data-types/arena.c"
#include "platform/window.c"
#include "data-types/define.c"
#include "renderer.c"

i32 main() {
  Arena arena = arena_create(1<<28);
  
  WindowState windowState = window_init(200, 100);
  ASSERT(renderer_init(&arena, &windowState, "Hello vulkan"), __FILE__, __LINE__, "Failed to initialize renderer\n");

  while(windowState.open) {
    render();
    window_update(&windowState);
  };

  renderer_shutdown();
  window_destroy(&windowState);
  scratch_free();

  arena_destroy(&arena);
  return 0;
}
