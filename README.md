# cylander

One window for a Cyrius program, whichever desktop there is: Wayland, or [aethersafha](https://github.com/MacCracken/aethersafha)
on AGNOS. Pixels go out; keys, pointer, sizes and closing come in, the same on both. No libwayland and no C.

A game has its pictures made by the graphics card, and for that there is [another kind of window](docs/guides/graphics-card.md),
with the same events. It is a bundle of its own and does need libwayland. A program that does not ask for it has nothing of
either.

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
| Keys: press, release, repeat; Linux's number and the USB HID usage of each | yes | yes |
| Keys with Ctrl | yes, every one that reaches the window | with `CYL_CHORDS`, but for Ctrl with Tab, Q and F2 to F10 ¹; without it C, X, V and A, with `CYL_CLIPBOARD` |
| Shift, Ctrl, Alt, Super with every event | yes | yes |
| Pointer, five buttons, wheel in 120ths of a detent and in pixels | yes | yes, whole detents, no sideways |
| Pointer leaves the window | yes | no |
| The pointer held in the window, and how far the mouse goes: `cyl_hold_pointer` | where the desktop can | no |
| A new size, a least size, closing | yes | yes; the least size is kept by the program only |
| The whole screen: `cyl_set_fullscreen` | yes | no |
| Title | yes | what `cyl_set_title` says, behind the desktop's own name for the program ¹ |
| Cursor: arrow, text, hand, none | yes | yes ¹ |
| Copy and paste of text, with `CYL_CLIPBOARD` | yes, as long as the window is there | yes, and the desktop keeps it |
| The desktop's theme, with `CYL_THEME` | no: Wayland has no word for it | yes, by its name in rupa, and every change |
| A frame with a title bar | where the desktop draws one | yes |
| Pixels with an alpha of their own, with `CYL_PREMULTIPLIED` | no | yes |
| A window that the graphics card draws into, with `dist/cylander-gpu.cyr` | yes | no |

¹ If the desktop says that it can. aethersafha 0.19.9 and older does not, and is then sent nothing of it.

`cyl_has` answers for what one of them lacks. Where a program is started is found out by `cyl_open`: AGNOS is
aethersafha; on Linux `$SETU_SOCKET` names an aethersafha, and anything else is Wayland.

## What it holds to

- A desktop is not trusted. Every length and size is checked before it is used, and noise is one of the tests.
- A desktop that hangs or dies does not hang the program. What cannot be sent within 2 seconds ends the window, and
  `cyl_next` answers -1.
- A window that there is no buffer for opens smaller, in its shape, and so does a new size. AGNOS without the memory of a
  graphics card has 2 MB for a frame, and aethersafha takes 32 MB at most.
- A key whose release is lost in a full channel of AGNOS is let go of, and does not repeat for good. With `CYL_CHORDS` every key
  says which modifiers are held, also one that went down before the window had the keyboard.
- AGNOS has 16 buffers for all programs. A window that took another size gives the one before back within a quarter of a
  second, also when it sleeps: `cyl_due` says when.
- A frame that is on the screen is never drawn into: there are two, and `cyl_pixels` is 0 while the desktop has both.
- A program that asks for what was copied and never takes it, or closes the pipe, holds up nothing and ends nothing.
- A frame, an event and a new size on Wayland cost the heap nothing.
- Nothing is global but the last error, and for the graphics card where libwayland is, so a program may have several windows.

## For the graphics card

```
var win = cyl_gpu_open("Title", "app-id", 1280, 720, 320, 180, CYL_NO_REPEAT);
var s = gpu_surface_wayland_new(ctx, cyl_gpu_display(win), cyl_gpu_surface(win));      # mabda's, or soorat's SrWindow_new_with_gpu
```

Then `cyl_next` and the rest as above, without `cyl_pixels` and `cyl_present`: [the guide](docs/guides/graphics-card.md) has the loop, and
`programs/gpu.cyr` something to see. The program has to run with C's library, as mabda's starter makes them, and libwayland 1.20 or
later has to be there. [Why it is done so](docs/adr/002-a-window-for-the-graphics-card.md).

## Copy and paste

```
var win = cyl_open(CYL_ANY, "Title", "app-id", 800, 560, 520, 380, CYL_CLIPBOARD);
...
if (cyl_event_kind(&ev) == CYL_EV_KEY && cyl_event_value(&ev) == 1 && cyl_event_mods(&ev) == CYL_CTRL) {
    if (takhti_key(cyl_event_usage(&ev)) == TAKHTI_COPY) { cyl_copy(win, text, n); }
    if (takhti_key(cyl_event_usage(&ev)) == TAKHTI_PASTE) { cyl_paste(win); }
}
if (cyl_event_kind(&ev) == CYL_EV_PASTE) { insert(cyl_pasted(win), cyl_pasted_len(win)); }
```

Text only, UTF-8, and 64 KB of it at most, on both desktops. A paste comes as an event, because another program has to give
it first. On aethersafha this is [takhti](https://github.com/MacCracken/takhti).

## Use it

```toml
[deps.setu]
git = "https://github.com/MacCracken/setu.git"
tag = "0.13.0"
modules = ["dist/setu.cyr"]

[deps.takhti]
git = "https://github.com/MacCracken/takhti.git"
tag = "0.1.0"
modules = ["dist/takhti.cyr"]

[deps.cylander]
git = "https://github.com/MacCracken/cylander.git"
tag = "0.5.0"
modules = ["dist/cylander.cyr"]        # for the graphics card "dist/cylander-gpu.cyr" behind it
```

`setu` and `takhti` before it. setu does not compile for Windows, and so neither does this.

- [Moving an application over](docs/guides/adopting.md), for those with a Wayland client of their own
- [With dhancha](docs/guides/dhancha.md), for those with widgets
- [A window that the graphics card draws into](docs/guides/graphics-card.md), for games
- [Why one contract](docs/adr/001-one-window-contract.md), [what is missing](docs/development/roadmap.md)

## Checks

`bash scripts/gates.sh`, about 30 seconds: 672 assertions on x86_64 and again on aarch64 under qemu, against two small
desktops written for it. 274 for the window of the graphics card, through libwayland-client, with the same keys, pointer and
clipboard; a few lines of C play the graphics library there. And the demo in either window against a desktop made of
libwayland-server, which takes every request apart itself, at seat versions 1, 5 and 9: both have to say the same.

Run on 2026-12-29 in puka, jalwa and thoth on Hyprland 0.57.2 without a screen, and in those, crab and abacus on aethersafha
0.18.7 on AGNOS 1.59.0 in QEMU. On 2026-12-31 puka, voyager and a small program with `CYL_CHORDS`,
titles and cursors ran in QEMU on AGNOS 1.59.2, on the aethersafha that is to be 0.20.0 and has all three. The small one also
ran there on Linux, and on aethersafha 0.19.8, which has none of them, where nothing else was different.

On 2027-01-01 the window for the graphics card ran on Hyprland 0.57.2 without a screen, drawn by an AMD card through mabda 4.5.4:
`programs/gpu.cyr`, and kiran's viewer with its window taken from here. Its tests passed with libwayland 1.20, 1.22 and 1.26.

**None of it has been run on a machine of its own or on a Wayland desktop with a screen and a person at it.**

GPL-3.0-only.
