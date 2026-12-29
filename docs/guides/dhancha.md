# With dhancha

dhancha has a loop that takes its desktop as a *source*: a descriptor and two functions. This makes one of a window of
cylander's, and with dhancha 0.14.0 its text fields copy, cut and paste. abacus 1.1.0 is built like this. It ran against
libwayland and on aethersafha 0.18.6 on 2026-12-28, with text copied there and back.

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
        if (kind == CYL_EV_PASTE) { return window_event(DH_EV_PASTE, cyl_pasted(win), cyl_pasted_len(win)); }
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
    # What setu cannot take yet, cyl_next presents again, in as many ms as cyl_due says.
    if (cyl_present(win) < 0) { return 0 - 6; }
    return 0;
}

    var win = cyl_open(CYL_ANY, "Title", "app-id", 800, 560, 520, 380, CYL_NO_REPEAT | CYL_CLIPBOARD);
    var src[32];
    store64(&src + DH_SOURCE_CTX, win);
    store64(&src + DH_SOURCE_FD, cyl_fd(win));
    store64(&src + DH_SOURCE_POLL, &window_poll);
    store64(&src + DH_SOURCE_PRESENT, &window_present);
    dh_clipboard_set(win, &cyl_copy, &cyl_paste, &cyl_due);
    dh_loop_run(surf, font, &src);
```

⚠ `dh_clipboard_set` also tells the loop when to look again though the descriptor says nothing. Without it a paste on
Wayland waits for the next event, and so does a frame that setu could not take.

**The desktop's theme.** Add `CYL_THEME` to the flags. `cyl_theme(win)` has its name as soon as the window is there, "" from a desktop that
does not say, and `rupa_theme_by_name` the colours for it. Where the poll meets a `CYL_EV_THEME`, set the new theme and hand dhancha a
`WINDOW_CONFIGURE` in the size the window has: everything is drawn again. abacus does it so (`src/window/shell.cyr`), and lets
its user choose another theme for it alone.

⚠ `CYL_NO_REPEAT`: dhancha repeats held keys itself, and would take one of ours for a second press.

A finger on a touchpad moves by less than a detent at a time, and the lines above drop that. A program that wants it adds
the parts up until there is a whole one.
