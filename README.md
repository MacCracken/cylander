# cylander

One window for a Cyrius program, whichever desktop there is: Wayland, or [aethersafha](https://github.com/MacCracken/aethersafha)
on AGNOS. Pixels go out; keys, pointer, sizes and closing come in, the same on both. No libwayland and no C.

```
var win = cyl_open(CYL_ANY, "Title", "app-id", 800, 560, 520, 380, 0);
if (win == 0) { var why = cyl_error_text(); file_write(2, why, strlen(why)); return 1; }
var ev[72];
var dirty = 1;
loop {
    var r = cyl_next(win, &ev);
    while (r == 1) {
        if (cyl_event_kind(&ev) == CYL_EV_CLOSE) { cyl_close(win); return 0; }
        if (cyl_event_kind(&ev) == CYL_EV_RESIZE) { cyl_resize(win); }
        dirty = 1;
        r = cyl_next(win, &ev);
    }
    if (r < 0) { return 1; }                       # the desktop is gone
    if (dirty == 1) {
        var px = cyl_pixels(win);                  # XRGB8888, cyl_width by cyl_height; 0 is "not now"
        if (px != 0) { draw(px); cyl_present(win); dirty = 0; }
    }
    cyl_wait(win, 0 - 1);
}
```

`programs/demo.cyr` is that with something to see. `cyrius build programs/demo.cyr build/demo && build/demo`

## What it gives

| | Wayland | aethersafha |
|---|---|---|
| Keys: press, release, repeat; Linux's number and the USB HID usage of each | yes | yes, none while Ctrl is held |
| Shift, Ctrl, Alt, Super with every event | yes | yes |
| Pointer, five buttons, wheel in 120ths of a detent and in pixels | yes | yes, whole detents, no sideways |
| Pointer leaves the window | yes | no |
| A new size, a least size, closing | yes | yes; the least size is kept by the program only |
| Title, cursor (arrow, text, hand, none) | yes | no |
| A frame with a title bar | where the desktop draws one | yes |

`cyl_has` answers for what one of them lacks. Where a program is started is found out by `cyl_open`: AGNOS is
aethersafha; on Linux `$SETU_SOCKET` names an aethersafha, and anything else is Wayland.

## What it holds to

- A desktop is not trusted. Every length and size is checked before it is used, and noise is one of the tests.
- A desktop that hangs or dies does not hang the program. What cannot be sent within 2 seconds ends the window, and
  `cyl_next` answers -1.
- A frame that is on the screen is never drawn into: there are two, and `cyl_pixels` is 0 while the desktop has both.
- A frame, an event and a new size on Wayland cost the heap nothing.
- Nothing is global but the last error, so a program may have several windows.

## Use it

```toml
[deps.setu]
git = "https://github.com/MacCracken/setu.git"
tag = "0.9.2"
modules = ["dist/setu.cyr"]

[deps.cylander]
git = "https://github.com/MacCracken/cylander.git"
tag = "0.1.0"
modules = ["dist/cylander.cyr"]
```

`setu` before it: cylander is a client of it. It does not compile for Windows, and so neither does this.

- [Moving an application over](docs/guides/adopting.md), for those with a Wayland client of their own
- [With dhancha](docs/guides/dhancha.md), for those with widgets
- [Why one contract](docs/adr/001-one-window-contract.md), [what is missing](docs/development/roadmap.md)

## Checks

`bash scripts/gates.sh`, about 10 seconds: 303 assertions on x86_64 and again on aarch64 under qemu, against two small
desktops written for it; and the demo against a desktop made of libwayland-server, which takes every request apart
itself, at seat versions 1, 5 and 9.

**It has not been run on AGNOS, on aethersafha, or on a Wayland desktop with a screen.** The build for AGNOS is
checked, and its transport is setu's.

GPL-3.0-only.
