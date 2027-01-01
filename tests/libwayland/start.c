/* start.c - starts a Cyrius object as mabda's starter does, in a process with C's library, and plays the graphics library.
 *
 * A Vulkan driver shows its pictures over the program's own connection: with a queue of its own, which it waits on, and so it
 * reads from the connection what was meant for the program. Some have a thread that does. Both are here, with plain
 * memory in the place of a graphics card: scripts/gpu.sh.
 *
 * cyl_main gets the addresses of what is below.
 */
#define _GNU_SOURCE
#include <malloc.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>
#ifdef FACES
#include "xdg-shell.h"
#include "xdg-decoration.h"
#include "cursor-shape.h"
#include "pointer-constraints.h"
#include "relative-pointer.h"
#endif

extern long _cyrius_init(void), alloc_init(void), cyl_main(void **table);

struct card {
    struct wl_display *display, *as_ours;
    struct wl_surface *surface;
    struct wl_event_queue *queue;
    struct wl_registry *registry;
    struct wl_shm *shm;
    struct wl_callback *frame;
    pthread_t thread;
    volatile int ends;
};

static void global(void *data, struct wl_registry *r, uint32_t name, const char *is, uint32_t version) {
    struct card *c = data;
    if (!strcmp(is, "wl_shm")) c->shm = wl_registry_bind(r, name, &wl_shm_interface, 1);
}
static void global_gone(void *data, struct wl_registry *r, uint32_t name) {}
static const struct wl_registry_listener registry = { global, global_gone };
static void format(void *data, struct wl_shm *s, uint32_t f) {}
static const struct wl_shm_listener formats = { format };

static struct card *card_new(struct wl_display *display, struct wl_surface *surface) {
    struct card *c = calloc(1, sizeof *c);
    c->display = display;
    c->queue = wl_display_create_queue(display);
    c->as_ours = wl_proxy_create_wrapper(display);
    wl_proxy_set_queue((struct wl_proxy *)c->as_ours, c->queue);
    c->surface = wl_proxy_create_wrapper(surface);
    wl_proxy_set_queue((struct wl_proxy *)c->surface, c->queue);
    c->registry = wl_display_get_registry(c->as_ours);
    wl_registry_add_listener(c->registry, &registry, c);
    if (wl_display_roundtrip_queue(display, c->queue) < 0 || !c->shm) return NULL;
    wl_shm_add_listener(c->shm, &formats, c);
    return c;
}
static void released(void *data, struct wl_buffer *b) { wl_buffer_destroy(b); }
static const struct wl_buffer_listener buffer = { released };
static void shown(void *data, struct wl_callback *cb, uint32_t time) {
    wl_callback_destroy(cb);
    ((struct card *)data)->frame = NULL;
}
static const struct wl_callback_listener frame = { shown };

/* A picture of one colour, and then it waits until the one before was shown. 1, or 0 when the connection is lost. */
static long card_show(struct card *c, long w, long h, long color) {
    int fd = memfd_create("card", MFD_CLOEXEC);
    long size = 4 * w * h;
    if (ftruncate(fd, size)) return 0;
    uint32_t *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    for (long i = 0; i < w * h; i++) p[i] = color;
    munmap(p, size);
    struct wl_shm_pool *pool = wl_shm_create_pool(c->shm, fd, size);
    struct wl_buffer *b = wl_shm_pool_create_buffer(pool, 0, w, h, 4 * w, WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    wl_buffer_add_listener(b, &buffer, c);
    while (c->frame) if (wl_display_dispatch_queue(c->display, c->queue) < 0) return 0;
    wl_surface_attach(c->surface, b, 0, 0);
    if (wl_surface_get_version(c->surface) >= 4) wl_surface_damage_buffer(c->surface, 0, 0, w, h);
    else wl_surface_damage(c->surface, 0, 0, w, h);
    c->frame = wl_surface_frame(c->surface);
    wl_callback_add_listener(c->frame, &frame, c);
    wl_surface_commit(c->surface);
    return wl_display_flush(c->display) >= 0;
}
/* Waits until that one was shown. */
static long card_wait(struct card *c) {
    while (c->frame) if (wl_display_dispatch_queue(c->display, c->queue) < 0) return 0;
    return 1;
}

static void *reads(void *data) {
    struct card *c = data;
    struct pollfd p = { wl_display_get_fd(c->display), POLLIN };
    while (!c->ends) {
        while (wl_display_prepare_read_queue(c->display, c->queue)) wl_display_dispatch_queue_pending(c->display, c->queue);
        if (poll(&p, 1, 20) < 1) { wl_display_cancel_read(c->display); continue; }
        if (wl_display_read_events(c->display) < 0 || wl_display_dispatch_queue_pending(c->display, c->queue) < 0) break;
    }
    return NULL;
}
static long card_thread(struct card *c) { return pthread_create(&c->thread, NULL, reads, c) == 0; }

static long card_end(struct card *c) {
    c->ends = 1;
    if (c->thread) pthread_join(c->thread, NULL);
    wl_display_roundtrip_queue(c->display, c->queue);           /* the last buffer comes back */
    if (c->frame) wl_callback_destroy(c->frame);
    wl_shm_destroy(c->shm);
    wl_registry_destroy(c->registry);
    wl_proxy_wrapper_destroy(c->surface);
    wl_proxy_wrapper_destroy(c->as_ours);
    wl_event_queue_destroy(c->queue);
    free(c);
    return 0;
}

/* Whether what src/gpu.cyr says of an interface is what wayland-scanner makes of its XML: the names and arguments of its
 * requests and events as far as ours go, and what its requests make. What is there from a later version on starts with a digit. */
#ifdef FACES
static int differ(const char *face, const char *what, int n, const struct wl_message *ours, int all, const struct wl_message *theirs) {
    if (n > all) { printf("%s has %d %s and not %d\n", face, all, what, n); return 1; }
    for (int i = 0; i < n; i++) {
        if (strcmp(ours[i].name, theirs[i].name) || strcmp(ours[i].signature, theirs[i].signature)) {
            printf("%s: %s %s and not %s %s\n", face, theirs[i].name, theirs[i].signature, ours[i].name, ours[i].signature);
            return 1;
        }
        const struct wl_interface *made = theirs[i].signature[0] == 'n' ? theirs[i].types[0] : NULL;
        if (made && ours[i].types[0] && strcmp(made->name, ours[i].types[0]->name) && strstr(ours[i].name, "get_") == ours[i].name
            && strcmp(ours[i].name, "get_popup") && strcmp(ours[i].name, "get_tablet_tool_v2")) {
            printf("%s.%s makes %s and not %s\n", face, ours[i].name, made->name, ours[i].types[0]->name);
            return 1;
        }
    }
    /* The events have to be all there are in the first version: libwayland ends the connection for one that it does not know. */
    if (!strcmp(what, "events") && n < all && !(theirs[n].signature[0] >= '2' && theirs[n].signature[0] <= '9')) {
        printf("%s: the event %s is missing\n", face, theirs[n].name);
        return 1;
    }
    return 0;
}
static long faces_differ(const struct wl_interface *ours, long n) {
    const struct wl_interface *theirs[] = {
        &xdg_toplevel_interface, &xdg_surface_interface, &xdg_wm_base_interface, &zxdg_toplevel_decoration_v1_interface,
        &zxdg_decoration_manager_v1_interface, &wp_cursor_shape_device_v1_interface, &wp_cursor_shape_manager_v1_interface,
        &zwp_locked_pointer_v1_interface, &zwp_pointer_constraints_v1_interface, &zwp_relative_pointer_v1_interface,
        &zwp_relative_pointer_manager_v1_interface,
    };
    int bad = n != sizeof theirs / sizeof *theirs;
    for (int i = 0; i < n && !bad; i++) {
        if (strcmp(ours[i].name, theirs[i]->name)) { printf("%s and not %s\n", theirs[i]->name, ours[i].name); return 1; }
        bad += differ(ours[i].name, "requests", ours[i].method_count, ours[i].methods, theirs[i]->method_count, theirs[i]->methods);
        bad += differ(ours[i].name, "events", ours[i].event_count, ours[i].events, theirs[i]->event_count, theirs[i]->events);
    }
    return bad;
}
#else
static long faces_differ(const struct wl_interface *ours, long n) { return 0; }
#endif

/* libwayland says what it ends a connection for, which some tests are after. */
static void quiet(const char *f, va_list a) {}
static long hush(long is) { wl_log_set_handler_client(is ? quiet : (void *)vprintf); return 0; }
/* The bytes that C's side has in use: a window that is closed has left nothing there. */
static long in_use(void) { return mallinfo2().uordblks; }

int main(void) {
    _cyrius_init();
    alloc_init();
    void *table[] = { card_new, card_show, card_wait, card_thread, card_end, faces_differ, wl_proxy_get_id, hush, in_use };
    return cyl_main(table);
}
