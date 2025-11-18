#ifndef WINDOW_IMPL
#define WINDOW_IMPL
#include <stdint.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-client.h>
#include "xdg-shell-protocol.h"
#include "xdg-decoration.h"
#include "xdg-relative-pointer.h"
#include "pointer-constraints.h"
#include "fractional-scale.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <string.h>
#include <wayland-util.h>

#include "../data-types/define.c"

#define WINDOW_CHECK(expr) ASSERT((expr) != -1, __FILE__, __LINE__, "Failed in Wayland\n")
#define WINDOW_ASSERT(expr) ASSERT((expr), __FILE__, __LINE__, "Failed in Wayland\n")

typedef struct {
  struct {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_surface *surface;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_keyboard *keyboard;
    struct wp_fractional_scale_v1 *fractionalScale;
    struct zwp_relative_pointer_v1 *relativePointer;
    struct zwp_pointer_constraints_v1 *pointerConstraint;

    struct wp_fractional_scale_manager_v1 *fractionalScaleManager;
    struct zwp_relative_pointer_manager_v1 *relativePointerManager;
  } wayland;

  struct {
    struct xdg_wm_base *shell;
    struct xdg_surface *surface;
    struct xdg_toplevel *top;
    struct zxdg_decoration_manager_v1 *decorationManager;
    struct zxdg_toplevel_decoration_v1 *decoration;
  } xdg;

  b8 open;
  u16 width;
  u16 height;
} WindowState;

i32 shm_alloc(u64 size) {
	char name[8];
	name[0] = '/';
	name[7] = 0;
	for (uint8_t i = 1; i < 6; i++) {
		name[i] = (rand() & 23) + 97;
	}

	i32 fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, S_IWUSR | S_IRUSR | S_IWOTH | S_IROTH);
	shm_unlink(name);
	ftruncate(fd, size);

	return fd;
}

//temporary
struct wl_shm *shm;
struct wl_buffer* buffer;
u8 *pixels;

void resize(u16 width, u16 height) {
  i32 fd = shm_alloc(width * height * 4);
  pixels = mmap(0, width * height * 4, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

  struct wl_shm_pool* pool = wl_shm_create_pool(shm, fd, width * height * 4);
  buffer = wl_shm_pool_create_buffer(pool, 0, width, height, width * 4, WL_SHM_FORMAT_ARGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);
}

void draw(struct wl_surface* surface, u16 width, u16 height) {
  memset(pixels, 0xFFFFFFFF, width * height * 4);

  wl_surface_attach(surface, buffer, 0, 0);
  wl_surface_damage_buffer(surface, 0, 0, width, height);
  wl_surface_commit(surface);
}

void format(void* data, struct wl_shm *shmLocal, u32 name) {
  WindowState *windowState = data;
}

struct wl_shm_listener shmListener = {
  .format=format
};

void registry_global(void *data, struct wl_registry *registry, u32 name, const char* interface, u32 version) {
  WindowState *windowState = data;
  if(strcmp(interface, wl_compositor_interface.name) == 0) {
    WINDOW_ASSERT(windowState->wayland.compositor = wl_registry_bind(windowState->wayland.registry, name, &wl_compositor_interface, version));
  }
  else if(strcmp(interface, wl_seat_interface.name) == 0) {
    WINDOW_ASSERT(windowState->wayland.seat = wl_registry_bind(windowState->wayland.registry, name, &wl_seat_interface, version));
  }
  else if(strcmp(interface, zwp_pointer_constraints_v1_interface.name) == 0) {
    WINDOW_ASSERT(windowState->wayland.pointerConstraint = wl_registry_bind(windowState->wayland.registry, name, &zwp_pointer_constraints_v1_interface, version));
  }
  else if(strcmp(interface, zwp_relative_pointer_manager_v1_interface.name) == 0) {
    WINDOW_ASSERT(windowState->wayland.relativePointerManager = wl_registry_bind(windowState->wayland.registry, name, &zwp_relative_pointer_manager_v1_interface, version));
  }
  else if(strcmp(interface, wp_fractional_scale_manager_v1_interface.name) == 0) {
    WINDOW_ASSERT(windowState->wayland.fractionalScaleManager = wl_registry_bind(windowState->wayland.registry, name, &wp_fractional_scale_manager_v1_interface, version));
  }
  else if(strcmp(interface, xdg_wm_base_interface.name) == 0) {
    WINDOW_ASSERT(windowState->xdg.shell = wl_registry_bind(windowState->wayland.registry, name, &xdg_wm_base_interface, version));
  }
  else if(strcmp(interface, zxdg_decoration_manager_v1_interface.name) == 0) {
    WINDOW_ASSERT(windowState->xdg.decorationManager = wl_registry_bind(windowState->wayland.registry, name, &zxdg_decoration_manager_v1_interface, version));
  }
  //temporary
  else if(strcmp(interface, wl_shm_interface.name) == 0) {
    WINDOW_ASSERT(shm = wl_registry_bind(windowState->wayland.registry, name, &wl_shm_interface, version));
  }
}

void registry_global_remove(void *data, struct wl_registry *registry, u32 name) {
  //printf("registry global remove\n");
}

void noop() {
  //printf("NOOP ");
}

void surface_enter() {
  //printf("surface Entered\n");
}

void surface_leave() {
  //printf("surface Leave\n");
}

void pointer_enter() {
  //printf("pointer enter\n");
}

void pointer_leave() {
  //printf("pointer leave\n");
}

void pointer_motion() {
  //printf("pointer motion\n");
}

void pointer_button() {
  //printf("pointer button\n");
}

void pointer_axis() {
  //printf("pointer axis\n");
}

void pointer_frame() {
  //printf("pointer frame\n");
}

void relative_pointer_relative_motion(void *data, struct zwp_relative_pointer_v1 *relativePointer, u32 utimeHigh, u32 utimeLow,
  wl_fixed_t dx, wl_fixed_t dy, wl_fixed_t dxAcceleration, wl_fixed_t dyAcceleration) {
  /*
  printf("dx: %.2f, dy: %.2f, dxAccleration: %.2f, dyAccleration %.2f\n",
      wl_fixed_to_double(dx), wl_fixed_to_double(dy), wl_fixed_to_double(dxAcceleration), wl_fixed_to_double(dyAcceleration));
  */
}

void xdg_shell_ping(void* data, struct xdg_wm_base *shell, u32 serial) {
  xdg_wm_base_pong(shell, serial);
}

void xdg_surface_configure(void* data, struct xdg_surface *surface, u32 serial) {
  WindowState *windowState = data;
  xdg_surface_ack_configure(windowState->xdg.surface, serial);
}

void xdg_toplevel_configure(void* data, struct xdg_toplevel *top, i32 newWidth, i32 newHeight, struct wl_array *array) {
  //printf("xdg top level configure\n");
}

void xdg_toplevel_close(void* data, struct xdg_toplevel *top) {
  WindowState *windowState = data;
  windowState->open = false;
}

void xdg_decoration_configure(void *data, struct zxdg_toplevel_decoration_v1 *decoration, u32 mode) {
  WindowState *windowState = data;
  printf("xdg decoration configure\n");
  printf("mode: %d\n", mode);
  printf("client side decoration mode: %d\n", ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
  printf("server side decoration mode: %d\n", ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
}

struct wl_registry_listener registryListener = {
  .global = registry_global,
  .global_remove = registry_global_remove
};

struct wl_surface_listener surfaceListener = {
  .enter = surface_enter,
  .leave = surface_leave,
  .preferred_buffer_scale = noop,
  .preferred_buffer_transform = noop
};

struct wl_seat_listener seatListener = {
  .capabilities=noop,
  .name=noop
};

struct wl_pointer_listener pointerListener = {
  .enter=pointer_enter,
  .leave=pointer_leave,
  .motion=pointer_motion,
  .button=pointer_button,
  .axis=pointer_axis,
  .frame=pointer_frame,
  .axis_source=noop,
  .axis_stop=noop,
  .axis_discrete=noop,
  .axis_value120=noop,
  .axis_relative_direction=noop
};

struct wl_keyboard_listener keyboardListener = {
  .keymap=noop,
  .enter=noop,
  .leave=noop,
  .key=noop,
  .modifiers=noop,
  .repeat_info=noop
};

struct zwp_relative_pointer_v1_listener relativePointerListener = {
  .relative_motion=relative_pointer_relative_motion
};

struct wp_fractional_scale_v1_listener fractionalScaleListener = {
  .preferred_scale=noop
};

struct xdg_wm_base_listener xdgShellListener = {
  .ping = xdg_shell_ping
};

struct xdg_surface_listener xdgSurfaceListener = {
  .configure = xdg_surface_configure
};

struct xdg_toplevel_listener xdgTopListener = {
  .configure = xdg_toplevel_configure,
  .close = xdg_toplevel_close,
  .configure_bounds = noop,
  .wm_capabilities = noop,
};

struct zxdg_toplevel_decoration_v1_listener zxdgDecorationListener = {
  .configure=xdg_decoration_configure
};

WindowState window_init(u16 width, u16 height) { 
  WindowState windowState;
  
  windowState.width = width;
  windowState.height = height;
  windowState.open = true;

  //wayland
  WINDOW_ASSERT(windowState.wayland.display = wl_display_connect(NULL));
  WINDOW_ASSERT(windowState.wayland.registry =  wl_display_get_registry(windowState.wayland.display));
  WINDOW_CHECK(wl_registry_add_listener(windowState.wayland.registry, &registryListener, &windowState));

  WINDOW_CHECK(wl_display_roundtrip(windowState.wayland.display));

  WINDOW_ASSERT(windowState.wayland.compositor);
  WINDOW_ASSERT(windowState.wayland.surface = wl_compositor_create_surface(windowState.wayland.compositor));
  WINDOW_CHECK(wl_surface_add_listener(windowState.wayland.surface, &surfaceListener, &windowState));

  WINDOW_ASSERT(windowState.wayland.seat);
  WINDOW_CHECK(wl_seat_add_listener(windowState.wayland.seat, &seatListener, &windowState));

  WINDOW_ASSERT(windowState.wayland.pointer = wl_seat_get_pointer(windowState.wayland.seat));
  WINDOW_CHECK(wl_pointer_add_listener(windowState.wayland.pointer, &pointerListener, &windowState));
  WINDOW_ASSERT(windowState.wayland.keyboard = wl_seat_get_keyboard(windowState.wayland.seat));
  WINDOW_CHECK(wl_keyboard_add_listener(windowState.wayland.keyboard, &keyboardListener, &windowState));

  WINDOW_ASSERT(windowState.wayland.fractionalScaleManager);
  WINDOW_ASSERT(windowState.wayland.fractionalScale = wp_fractional_scale_manager_v1_get_fractional_scale(windowState.wayland.fractionalScaleManager, windowState.wayland.surface));
  WINDOW_CHECK(wp_fractional_scale_v1_add_listener(windowState.wayland.fractionalScale, &fractionalScaleListener, &windowState));

  WINDOW_ASSERT(windowState.wayland.relativePointerManager);
  WINDOW_ASSERT(windowState.wayland.relativePointer = zwp_relative_pointer_manager_v1_get_relative_pointer(windowState.wayland.relativePointerManager, windowState.wayland.pointer));
  WINDOW_CHECK(zwp_relative_pointer_v1_add_listener(windowState.wayland.relativePointer, &relativePointerListener, &windowState));

  //xdg
  WINDOW_ASSERT(windowState.xdg.shell);
  WINDOW_CHECK(xdg_wm_base_add_listener(windowState.xdg.shell, &xdgShellListener, &windowState));
  WINDOW_ASSERT(windowState.xdg.surface = xdg_wm_base_get_xdg_surface(windowState.xdg.shell, windowState.wayland.surface));
  WINDOW_CHECK(xdg_surface_add_listener(windowState.xdg.surface, &xdgSurfaceListener,&windowState));
  WINDOW_ASSERT(windowState.xdg.top = xdg_surface_get_toplevel(windowState.xdg.surface));
  WINDOW_CHECK(xdg_toplevel_add_listener(windowState.xdg.top, &xdgTopListener, &windowState));

  WINDOW_ASSERT(windowState.xdg.decorationManager);
  WINDOW_ASSERT(windowState.xdg.decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(windowState.xdg.decorationManager, windowState.xdg.top));
  WINDOW_CHECK(zxdg_toplevel_decoration_v1_add_listener(windowState.xdg.decoration, &zxdgDecorationListener, &windowState));

  wl_surface_commit(windowState.wayland.surface);
  
  return windowState;
}

void window_destroy(WindowState* windowState) {
  xdg_surface_destroy(windowState->xdg.surface);
  xdg_wm_base_destroy(windowState->xdg.shell);
  xdg_toplevel_destroy(windowState->xdg.top);
  zxdg_decoration_manager_v1_destroy(windowState->xdg.decorationManager);
  zxdg_toplevel_decoration_v1_destroy(windowState->xdg.decoration);

  wp_fractional_scale_manager_v1_destroy(windowState->wayland.fractionalScaleManager);
  wp_fractional_scale_v1_destroy(windowState->wayland.fractionalScale);
  zwp_pointer_constraints_v1_destroy(windowState->wayland.pointerConstraint);
  zwp_relative_pointer_manager_v1_destroy(windowState->wayland.relativePointerManager);
  zwp_relative_pointer_v1_destroy(windowState->wayland.relativePointer);
  wl_keyboard_destroy(windowState->wayland.keyboard);
  wl_pointer_destroy(windowState->wayland.pointer);
  wl_seat_destroy(windowState->wayland.seat);
  wl_surface_destroy(windowState->wayland.surface);
  wl_compositor_destroy(windowState->wayland.compositor);
  wl_registry_destroy(windowState->wayland.registry);
  wl_display_disconnect(windowState->wayland.display);
}

void window_update(WindowState* windowState) {
  wl_display_roundtrip(windowState->wayland.display);
}
#endif
