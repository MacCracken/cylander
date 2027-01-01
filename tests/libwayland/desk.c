/* desk.c - a desktop made of libwayland-server, the implementation the protocol comes with, for scripts/interop.sh.
 *
 * tests/desk.cyr was written by the same hand as the library, so both could have the same mistake. Here libwayland itself
 * takes every request apart: it ends the connection for a wrong length, type, id, version or descriptor, and its own
 * wl_shm checks the pools and buffers. What is below only answers, plays a few events, and says what it saw.
 *
 *   desk <socket name> <file for the last frame> <seat version> <compositor version> <bare: no decorations or shapes, and no holding of the pointer>
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <wayland-server.h>
#include "xdg-shell.h"
#include "xdg-decoration.h"
#include "cursor-shape.h"
#include "pointer-constraints.h"
#include "relative-pointer.h"

static struct wl_display *display;
static struct wl_resource *top, *xdg, *window, *keyboard, *pointer, *attached;
static const char *out;
static int commits, frames, shapes, cursors, pongs, acks, resized, step, damage;
static struct wl_resource *held, *relative;
static int holds, moved, full, back;

static void destroy(struct wl_client *c, struct wl_resource *r) { wl_resource_destroy(r); }
static void nothing() {}

struct surface { struct wl_resource *buffer, *callback; };

/* The clipboard: what the program offers is fetched by a pipe, then somebody else copies, and the program may paste that. */
static struct wl_resource *data_device, *source;
static int types, given, taken;
static uint32_t by;
static char got[256];
static void source_offer(struct wl_client *c, struct wl_resource *r, const char *type) { types += !strncmp(type, "text/plain", 10) || !strcmp(type, "UTF8_STRING"); }
static const struct wl_data_source_interface sources = { .offer = source_offer, .destroy = destroy, .set_actions = nothing };
static void source_gone(struct wl_resource *r) { if (source == r) source = NULL; }
static void create_source(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    struct wl_resource *n = wl_resource_create(c, &wl_data_source_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(n, &sources, NULL, source_gone);
}
static void offer_receive(struct wl_client *c, struct wl_resource *r, const char *type, int32_t fd) {
    if (!strcmp(type, "text/plain;charset=utf-8")) taken = write(fd, "400 60", 6);
    close(fd);
}
static const struct wl_data_offer_interface offers = { .accept = (void *)nothing, .receive = offer_receive, .destroy = destroy, .finish = (void *)nothing, .set_actions = nothing };
static int fetch(int fd, uint32_t mask, void *data) {
    int n = read(fd, got + given, sizeof got - 1 - given);
    if (n > 0) { given += n; return 0; }
    wl_event_source_remove(*(struct wl_event_source **)data);
    close(fd);
    /* Now it is another program's turn. */
    if (source) wl_data_source_send_cancelled(source);
    struct wl_resource *o = wl_resource_create(wl_resource_get_client(data_device), &wl_data_offer_interface, wl_resource_get_version(data_device), 0);
    wl_resource_set_implementation(o, &offers, NULL, NULL);
    wl_data_device_send_data_offer(data_device, o);
    wl_data_offer_send_offer(o, "image/png");
    wl_data_offer_send_offer(o, "text/plain;charset=utf-8");
    wl_data_device_send_selection(data_device, o);
    return 0;
}
static void set_selection(struct wl_client *c, struct wl_resource *r, struct wl_resource *s, uint32_t serial) {
    static struct wl_event_source *reader;
    int ends[2];
    source = s;
    by = serial;
    if (!s || pipe2(ends, O_CLOEXEC)) return;
    wl_data_source_send_send(s, "text/plain;charset=utf-8", ends[1]);
    close(ends[1]);
    reader = wl_event_loop_add_fd(wl_display_get_event_loop(display), ends[0], WL_EVENT_READABLE, fetch, &reader);
}
static const struct wl_data_device_interface devices = { .start_drag = (void *)nothing, .set_selection = set_selection, .release = destroy };
static void get_device_of(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *seat) {
    data_device = wl_resource_create(c, &wl_data_device_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(data_device, &devices, NULL, NULL);
}
static const struct wl_data_device_manager_interface manager = { .create_data_source = create_source, .get_data_device = get_device_of };

static void s_attach(struct wl_client *c, struct wl_resource *r, struct wl_resource *b, int32_t x, int32_t y) {
    ((struct surface *)wl_resource_get_user_data(r))->buffer = b;
}
static void s_damage(struct wl_client *c, struct wl_resource *r, int32_t x, int32_t y, int32_t w, int32_t h) { damage = w * h; }
static void s_frame(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    ((struct surface *)wl_resource_get_user_data(r))->callback = wl_resource_create(c, &wl_callback_interface, 1, id);
}
static void configure(int w, int h, int state) {
    struct wl_array states;
    wl_array_init(&states);
    if (state) *(uint32_t *)wl_array_add(&states, 4) = state;
    xdg_toplevel_send_configure(top, w, h, &states);
    xdg_surface_send_configure(xdg, wl_display_next_serial(display));
    wl_array_release(&states);
}
static void tap(uint32_t serial, uint32_t key) {
    wl_keyboard_send_key(keyboard, serial, 20, key, 1);
    wl_keyboard_send_key(keyboard, serial, 21, key, 0);
}
static void play(void) {
    uint32_t s = wl_display_next_serial(display);
    struct wl_array none;
    wl_array_init(&none);
    step++;
    if (step == 1 && keyboard) {
        wl_keyboard_send_enter(keyboard, s, window, &none);
        wl_keyboard_send_key(keyboard, s, 1, 42, 1);           /* Shift, A, and both up again */
        wl_keyboard_send_modifiers(keyboard, s, 1, 0, 0, 0);
        wl_keyboard_send_key(keyboard, s, 2, 30, 1);
        wl_keyboard_send_key(keyboard, s, 3, 30, 0);
        wl_keyboard_send_key(keyboard, s, 4, 42, 0);
        wl_keyboard_send_modifiers(keyboard, s, 0, 0, 0, 0);
    }
    if (step == 2 && pointer) {
        int v = wl_resource_get_version(pointer);
        wl_pointer_send_enter(pointer, s, window, wl_fixed_from_double(10.5), wl_fixed_from_int(20));
        if (v >= 5) wl_pointer_send_frame(pointer);
        wl_pointer_send_motion(pointer, 3, wl_fixed_from_int(200), wl_fixed_from_int(120));
        if (v >= 5) wl_pointer_send_frame(pointer);
        wl_pointer_send_button(pointer, s, 4, 0x110, 1);
        if (v >= 5) wl_pointer_send_frame(pointer);
        if (v >= 5) wl_pointer_send_axis_source(pointer, 0);
        if (v >= 8) wl_pointer_send_axis_value120(pointer, 0, 120);
        else if (v >= 5) wl_pointer_send_axis_discrete(pointer, 0, 1);
        wl_pointer_send_axis(pointer, 5, 0, wl_fixed_from_int(15));
        if (v >= 5) wl_pointer_send_frame(pointer);
    }
    if (step == 3) configure(640, 360, 0);
    /* M: the pointer is held, and let go. In between, once it is, the mouse moves. */
    if ((step == 7 || step == (moved ? moved + 2 : 11)) && keyboard) tap(s, 50);
    if (held && relative && !moved) {
        moved = step;
        zwp_relative_pointer_v1_send_relative_motion(relative, 0, 5000, wl_fixed_from_int(8), wl_fixed_from_int(-4), wl_fixed_from_int(4), wl_fixed_from_double(-2.5));
        zwp_relative_pointer_v1_send_relative_motion(relative, 0, 6000, wl_fixed_from_int(2), 0, wl_fixed_from_int(1), 0);
        if (wl_resource_get_version(pointer) >= 5) wl_pointer_send_frame(pointer);
    }
    if ((step == 13 || step == 17) && keyboard) tap(s, 87);    /* F11, the whole screen, and again */
    if ((step == 5 || step == 20) && keyboard) {                /* Ctrl+C, and when the other one has copied, Ctrl+V */
        uint32_t key = step == 5 ? 46 : 47;
        wl_keyboard_send_key(keyboard, s, 10, 29, 1);
        wl_keyboard_send_modifiers(keyboard, s, 4, 0, 0, 0);
        wl_keyboard_send_key(keyboard, key == 46 ? 777 : 778, 11, key, 1);
        wl_keyboard_send_key(keyboard, s, 12, key, 0);
        wl_keyboard_send_key(keyboard, s, 13, 29, 0);
        wl_keyboard_send_modifiers(keyboard, s, 0, 0, 0, 0);
    }
    if (step == 4) xdg_wm_base_send_ping(wl_resource_get_user_data(xdg), 99);
}
static void s_commit(struct wl_client *c, struct wl_resource *r) {
    struct surface *s = wl_resource_get_user_data(r);
    if (r != window) return;
    if (!s->buffer) { configure(0, 0, 0); return; }
    struct wl_shm_buffer *b = wl_shm_buffer_get(s->buffer);
    int w = wl_shm_buffer_get_width(b), h = wl_shm_buffer_get_height(b);
    commits++;
    if (w == 640) resized++;
    FILE *f = fopen(out, "wb");
    fprintf(f, "P6 %d %d 255\n", w, h);
    wl_shm_buffer_begin_access(b);
    for (int y = 0; y < h; y++) {
        uint32_t *row = (uint32_t *)((char *)wl_shm_buffer_get_data(b) + y * wl_shm_buffer_get_stride(b));
        for (int x = 0; x < w; x++) { fputc(row[x] >> 16, f); fputc(row[x] >> 8, f); fputc(row[x], f); }
    }
    wl_shm_buffer_end_access(b);
    fclose(f);
    wl_buffer_send_release(s->buffer);
    s->buffer = NULL;
    if (s->callback) { wl_callback_send_done(s->callback, commits); wl_resource_destroy(s->callback); s->callback = NULL; frames++; }
    play();
}
static const struct wl_surface_interface surface = {
    .destroy = destroy, .attach = s_attach, .damage = s_damage, .frame = s_frame, .set_opaque_region = nothing,
    .set_input_region = nothing, .commit = s_commit, .set_buffer_transform = nothing, .set_buffer_scale = nothing,
    .damage_buffer = s_damage, .offset = nothing,
};
static void create_surface(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    struct wl_resource *n = wl_resource_create(c, &wl_surface_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(n, &surface, calloc(1, sizeof(struct surface)), NULL);
}
static const struct wl_compositor_interface compositor = { .create_surface = create_surface, .create_region = nothing };

static void set_title(struct wl_client *c, struct wl_resource *r, const char *t) { printf("title %s\n", t); }
static void set_app(struct wl_client *c, struct wl_resource *r, const char *t) { printf("app %s\n", t); }
static void set_min(struct wl_client *c, struct wl_resource *r, int32_t w, int32_t h) { printf("least %dx%d\n", w, h); }
static void set_full(struct wl_client *c, struct wl_resource *r, struct wl_resource *output) { full++; configure(800, 450, XDG_TOPLEVEL_STATE_FULLSCREEN); }
static void unset_full(struct wl_client *c, struct wl_resource *r) { back++; configure(0, 0, XDG_TOPLEVEL_STATE_ACTIVATED); }
static const struct xdg_toplevel_interface toplevel = {
    .destroy = destroy, .set_parent = nothing, .set_title = set_title, .set_app_id = set_app, .show_window_menu = nothing,
    .move = nothing, .resize = nothing, .set_max_size = nothing, .set_min_size = set_min, .set_maximized = nothing,
    .unset_maximized = nothing, .set_fullscreen = set_full, .unset_fullscreen = unset_full, .set_minimized = nothing,
};
static void get_toplevel(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    top = wl_resource_create(c, &xdg_toplevel_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(top, &toplevel, NULL, NULL);
}
static void ack(struct wl_client *c, struct wl_resource *r, uint32_t serial) { acks++; }
static const struct xdg_surface_interface xsurface = {
    .destroy = destroy, .get_toplevel = get_toplevel, .get_popup = nothing, .set_window_geometry = nothing, .ack_configure = ack,
};
static void get_xdg_surface(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *s) {
    window = s;
    xdg = wl_resource_create(c, &xdg_surface_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(xdg, &xsurface, r, NULL);
}
static void pong(struct wl_client *c, struct wl_resource *r, uint32_t serial) { pongs += serial == 99; }
static const struct xdg_wm_base_interface wm = {
    .destroy = destroy, .create_positioner = nothing, .get_xdg_surface = get_xdg_surface, .pong = pong,
};

static void set_cursor(struct wl_client *c, struct wl_resource *r, uint32_t serial, struct wl_resource *s, int32_t x, int32_t y) { cursors++; }
static const struct wl_pointer_interface ptr = { .set_cursor = set_cursor, .release = destroy };
static const struct wl_keyboard_interface kbd = { .release = destroy };
static void get_pointer(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    pointer = wl_resource_create(c, &wl_pointer_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(pointer, &ptr, NULL, NULL);
}
static void get_keyboard(struct wl_client *c, struct wl_resource *r, uint32_t id) {
    keyboard = wl_resource_create(c, &wl_keyboard_interface, wl_resource_get_version(r), id);
    wl_resource_set_implementation(keyboard, &kbd, NULL, NULL);
    /* The layout comes as a descriptor beside the message, which the client has to survive. */
    FILE *f = tmpfile();
    fputs("xkb", f);
    fflush(f);
    wl_keyboard_send_keymap(keyboard, 1, fileno(f), 4);
    fclose(f);
    if (wl_resource_get_version(keyboard) >= 4) wl_keyboard_send_repeat_info(keyboard, 30, 400);
}
static const struct wl_seat_interface seat = { .get_pointer = get_pointer, .get_keyboard = get_keyboard, .get_touch = nothing, .release = destroy };

static void set_mode(struct wl_client *c, struct wl_resource *r, uint32_t mode) { printf("frame %u\n", mode); zxdg_toplevel_decoration_v1_send_configure(r, mode); }
static const struct zxdg_toplevel_decoration_v1_interface decoration = { .destroy = destroy, .set_mode = set_mode, .unset_mode = nothing };
static void get_decoration(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *t) {
    wl_resource_set_implementation(wl_resource_create(c, &zxdg_toplevel_decoration_v1_interface, 1, id), &decoration, NULL, NULL);
}
static const struct zxdg_decoration_manager_v1_interface decorations = { .destroy = destroy, .get_toplevel_decoration = get_decoration };
static void set_shape(struct wl_client *c, struct wl_resource *r, uint32_t serial, uint32_t shape) { shapes++; }
static const struct wp_cursor_shape_device_v1_interface device = { .destroy = destroy, .set_shape = set_shape };
static void get_device(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *p) {
    wl_resource_set_implementation(wl_resource_create(c, &wp_cursor_shape_device_v1_interface, 1, id), &device, NULL, NULL);
}
static const struct wp_cursor_shape_manager_v1_interface shaper = { .destroy = destroy, .get_pointer = get_device };

/* The pointer that is held. libwayland has checked what came; that the window and the pointer are the right ones is ours. */
static void unheld(struct wl_resource *r) { held = NULL; }
static const struct zwp_locked_pointer_v1_interface lock = { .destroy = destroy, .set_cursor_position_hint = nothing, .set_region = nothing };
static void lock_pointer(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *s, struct wl_resource *p, struct wl_resource *region, uint32_t lifetime) {
    if (held) { wl_resource_post_error(r, ZWP_POINTER_CONSTRAINTS_V1_ERROR_ALREADY_CONSTRAINED, "twice"); return; }
    held = wl_resource_create(c, &zwp_locked_pointer_v1_interface, 1, id);
    wl_resource_set_implementation(held, &lock, NULL, unheld);
    holds += s == window && p == pointer && !region && lifetime == ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_PERSISTENT;
    zwp_locked_pointer_v1_send_locked(held);
}
static const struct zwp_pointer_constraints_v1_interface constraints = { .destroy = destroy, .lock_pointer = lock_pointer, .confine_pointer = nothing };
static void unmoved(struct wl_resource *r) { relative = NULL; }
static const struct zwp_relative_pointer_v1_interface moves = { .destroy = destroy };
static void get_relative(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *p) {
    relative = wl_resource_create(c, &zwp_relative_pointer_v1_interface, 1, id);
    wl_resource_set_implementation(relative, &moves, NULL, unmoved);
}
static const struct zwp_relative_pointer_manager_v1_interface mover = { .destroy = destroy, .get_relative_pointer = get_relative };

static void bind(struct wl_client *c, void *what, uint32_t version, uint32_t id) {
    const struct wl_interface *i = what;
    struct wl_resource *r = wl_resource_create(c, i, version, id);
    const void *with = i == &wl_compositor_interface ? (void *)&compositor : i == &xdg_wm_base_interface ? (void *)&wm
        : i == &wl_data_device_manager_interface ? (void *)&manager : i == &wl_seat_interface ? (void *)&seat : i == &zxdg_decoration_manager_v1_interface ? (void *)&decorations
        : i == &zwp_pointer_constraints_v1_interface ? (void *)&constraints : i == &zwp_relative_pointer_manager_v1_interface ? (void *)&mover : (void *)&shaper;
    wl_resource_set_implementation(r, with, NULL, NULL);
    if (i == &wl_seat_interface) wl_seat_send_capabilities(r, 3);
}
static void gone(struct wl_listener *l, void *data) { wl_display_terminate(display); }
static struct wl_listener listener = { .notify = gone };
static void came(struct wl_listener *l, void *client) { wl_client_add_destroy_listener(client, &listener); }
static struct wl_listener coming = { .notify = came };
static int late(void *data) { printf("late\n"); wl_display_terminate(display); return 0; }

int main(int argc, char **argv) {
    out = argv[2];
    display = wl_display_create();
    if (wl_display_add_socket(display, argv[1])) return 2;
    wl_display_init_shm(display);
    wl_global_create(display, &wl_compositor_interface, atoi(argv[4]), (void *)&wl_compositor_interface, bind);
    wl_global_create(display, &xdg_wm_base_interface, 6, (void *)&xdg_wm_base_interface, bind);
    wl_global_create(display, &wl_seat_interface, atoi(argv[3]), (void *)&wl_seat_interface, bind);
    wl_global_create(display, &wl_data_device_manager_interface, 3, (void *)&wl_data_device_manager_interface, bind);
    if (atoi(argv[5]) == 0) {
        wl_global_create(display, &zxdg_decoration_manager_v1_interface, 1, (void *)&zxdg_decoration_manager_v1_interface, bind);
        wl_global_create(display, &wp_cursor_shape_manager_v1_interface, 1, (void *)&wp_cursor_shape_manager_v1_interface, bind);
        wl_global_create(display, &zwp_pointer_constraints_v1_interface, 1, (void *)&zwp_pointer_constraints_v1_interface, bind);
        wl_global_create(display, &zwp_relative_pointer_manager_v1_interface, 1, (void *)&zwp_relative_pointer_manager_v1_interface, bind);
    }
    wl_display_add_client_created_listener(display, &coming);
    wl_event_source_timer_update(wl_event_loop_add_timer(wl_display_get_event_loop(display), late, NULL), 15000);
    wl_display_run(display);
    printf("commits %d frames %d acks %d resized %d pongs %d shapes %d cursors %d\n", commits, frames, acks, resized > 0, pongs, shapes > 0, cursors > 0);
    printf("copied \"%s\" as %d types by serial %u, pasted %d bytes\n", got, types, by, taken);
    printf("held %d left %d full %d back %d\n", holds, held != NULL, full, back);
    wl_display_destroy(display);
    return 0;
}
