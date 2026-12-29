# With dhancha

dhancha 0.13.1 has a loop that takes its desktop as a *source*: a descriptor and two functions. This makes one of a window
of cylander's. It was built with the two bundles together and run against libwayland on 2026-12-28: a key typed there
was in a text field of dhancha's.

```
# The next event as dhancha has it, 0 for none, or below 0 once the desktop is gone.
fn window_poll(win): i64 {
    var ev[72];
    loop {
        var r = cyl_next(win, &ev);
        if (r <= 0) { return r; }
        var kind = cyl_event_kind(&ev);
        var v = cyl_event_value(&ev);
        if (kind == CYL_EV_KEY && cyl_event_usage(&ev) != 0) { return window_event(KEY, cyl_event_usage(&ev), v); }
        if (kind == CYL_EV_MOTION) { return window_event(POINTER_MOVE, cyl_event_x(&ev), cyl_event_y(&ev)); }
        if (kind == CYL_EV_BUTTON) { return window_event(POINTER_BTN, cyl_event_code(&ev), v); }
        if (kind == CYL_EV_WHEEL && v / 120 != 0) { return window_event(POINTER_SCROLL, v / 120, 0); }
        if (kind == CYL_EV_FOCUS) { return window_event(FOCUS, v, 0); }
        if (kind == CYL_EV_CLOSE) { return window_event(WINDOW_CLOSE, 0, 0); }
        if (kind == CYL_EV_RESIZE) {
            if (cyl_resize(win) == 0) { return window_event(WINDOW_CONFIGURE, cyl_width(win), cyl_height(win)); }
        }
    }
    return 0;
}
fn window_event(kind, a, b): i64 {
    var ev = dh_event_scratch(kind);
    dh_event_set_payload(ev, a, b);
    return ev;
}

# -45 is dhancha's "not now, ask again".
fn window_present(win, surf, font): i64 {
    var px = cyl_pixels(win);
    if (px == 0) { return 0 - 45; }
    var sds = dh_surface_render(surf, font);
    if (sds == 0) { return 0 - 40; }
    memcpy(px, sd_surface_pixels(sds), 4 * cyl_width(win) * cyl_height(win));
    if (cyl_present(win) < 0) { return 0 - 6; }
    if (cyl_due(win) >= 0) { return 0 - 45; }      # setu could not take it yet
    return 0;
}

    var win = cyl_open(CYL_ANY, "Title", "app-id", 800, 560, 520, 380, CYL_NO_REPEAT);
    var src[32];
    store64(&src + DH_SOURCE_CTX, win);
    store64(&src + DH_SOURCE_FD, cyl_fd(win));
    store64(&src + DH_SOURCE_POLL, &window_poll);
    store64(&src + DH_SOURCE_PRESENT, &window_present);
    dh_loop_run(surf, font, &src);
```

⚠ `CYL_NO_REPEAT`: dhancha repeats held keys itself, and would take one of ours for a second press.

A finger on a touchpad moves by less than a detent at a time, and the lines above drop that. A program that wants it adds
the parts up until there is a whole one.
