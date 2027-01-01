# A window that the graphics card draws into

For a program whose pictures are made by mabda, soorat or another library over Vulkan. Keys, pointer, sizes and the rest are as with
every window of cylander's; only the pixels are not. On Wayland, in a program with C's library, as mabda's starter makes them.

```toml
[deps.cylander]
git = "https://github.com/MacCracken/cylander.git"
tag = "0.5.0"
modules = ["dist/cylander.cyr", "dist/cylander-gpu.cyr"]     # in this order, behind setu and takhti
```

## Opening it

```
var win = cyl_gpu_open("Title", "app-id", 1280, 720, 320, 180, CYL_NO_REPEAT);
if (win == 0) { say(cyl_error_text()); return 1; }

# mabda
var s = gpu_surface_wayland_new(ctx, cyl_gpu_display(win), cyl_gpu_surface(win));
# or soorat
var how: SrWindowConfig;
SrWindowConfig_new("Title", 5, cyl_width(win), cyl_height(win), &how);
var t, window = SrWindow_new_with_gpu(ctx, cyl_gpu_display(win), cyl_gpu_surface(win), cyl_width(win), cyl_height(win), &how);
```

`cyl_gpu_display` is libwayland's `wl_display*` and `cyl_gpu_surface` its `wl_surface*`. ⚠ The size is what `cyl_width` and
`cyl_height` say, and not what was asked for.

## The loop

```
var ev[72];
var ends = 0;
while (ends == 0) {
    var r = cyl_next(win, &ev);
    while (r == 1) {
        var kind = cyl_event_kind(&ev);
        if (kind == CYL_EV_CLOSE) { ends = 1; }
        if (kind == CYL_EV_RESIZE) { cyl_resize(win); SrWindow_resize(window, cyl_width(win), cyl_height(win)); }
        if (kind == CYL_EV_KEY) { key(cyl_event_usage(&ev), cyl_event_value(&ev)); }       # the USB HID usage; 1, or 0 let go
        if (kind == CYL_EV_RELATIVE) { turn(cyl_event_x(&ev), cyl_event_y(&ev)); }         # in 1/256 pixel
        if (kind == CYL_EV_FOCUS && cyl_event_value(&ev) == 0) { nothing_is_held(); }
        r = cyl_next(win, &ev);
    }
    if (r < 0) { break; }                                                                    # the desktop is gone
    draw();                                                                                  # and show it, by the library
}
# ⛔ In this order: the library's surface is made of the window's.
SrWindow_drop(window);
cyl_close(win);
```

- **There is no `cyl_wait`**: showing a picture waits for the screen. A program that does not draw all the time waits with it as ever.
  The graphics library reads the connection too, and what it has read for the window is not lost: `cyl_wait` and `cyl_due` know of it.
  ⚠ The descriptor of `cyl_fd` does not. Whoever waits for it by themselves asks `cyl_due` right before.
- **`cyl_pixels` is 0 and `cyl_present` is below 0**, always, and `cyl_error` is `CYL_ERR_NO_PIXELS`. `cyl_shown` is always 1.
- **Handle every event before the next picture.** A new size is answered as soon as it is read, and a desktop may refuse a picture of
  the old one after that.
- **When the keyboard goes, no release comes** for what was held. `CYL_EV_FOCUS` with 0 is the word for all of them.
- **While nobody sees the window**, on another workspace for one, mabda waits up to a second for each picture. The loop goes on, and a
  game has to live with a turn that took so long.
- **All calls from one thread.**

## The pointer of a game

```
if (cyl_hold_pointer(win, 1) == 0) { ... }      # this desktop cannot; cyl_has(win, CYL_HAS_HOLD) says so before
```

The pointer then stays where it is and is not seen, no `CYL_EV_MOTION` comes, and `CYL_EV_RELATIVE` says how far the mouse went: `x` to the
right and `y` down, in 1/256 pixel, as the mouse says it and without the desktop's acceleration. Buttons and the wheel are as ever.

The desktop has the last word. It lets go when the user turns to another window, and holds the pointer again when they come back,
without being asked. `cyl_pointer_held` says how it is now. `cyl_hold_pointer(win, 0)` gives it back, for a menu.

`cyl_set_fullscreen(win, 1)` asks for the whole screen. The answer is a `CYL_EV_RESIZE`, and `cyl_fullscreen` says whether it is so, also when
it was the user's own doing. With 0 the window has the size from before.

Both are there for the windows of `cyl_open` too. aethersafha has neither.

## Seeing it

`programs/gpu.cyr` is all of this with something to see: a square at the pointer, a floor that turns with the held mouse, and a light for
every key that is down. It needs mabda beside this folder, with its library.

```
bash scripts/gpu-demo.sh && build/gpu-demo
```

M holds the pointer, F11 is the whole screen, Esc ends it, and every event is a line on the terminal.
