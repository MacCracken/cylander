# Moving an application over

thoth, puka, jalwa and cyrius-doom each had a Wayland client of the same shape, with setu beside it. The first three and crab
moved over with 0.2.1, and what they came upon is below. cyrius-doom has not.

| Theirs (`gwl_win_`, `win_`, `jlw_win_`) | cylander |
|---|---|
| `win_backend_select`, `gwl_win_open_say` | `cyl_desktop`; `cyl_error_text` after a `cyl_open` that gave 0 |
| `win_open(title, w, h …)` | `cyl_open(CYL_ANY, title, app_id, w, h, min_w, min_h, CYL_KEEP)` |
| `win_fd`, `gwl_win_wait` | `cyl_fd` and `cyl_due`; `cyl_wait` |
| `win_size_px(win, out16)` | `cyl_width`, `cyl_height` |
| `win_poll_events`, `win_next_key`, `win_next_scroll`, `gwl_win_next_pointer` | `cyl_next`, until it is not 1 |
| `WIN_EV_CLOSE` for a close and for a lost desktop alike | `CYL_EV_CLOSE`, and -1 from `cyl_next` |
| `win_resize_apply` | `cyl_resize` |
| `win_present_begin` | `cyl_pixels`. ⚠ It may be 0, and it is another address each time |
| `win_present_commit(win, x, y, w, h)` | `cyl_present_part`, or `cyl_present` for all of it |
| `WIN_EV_FRAME`, `gwl_win_ready` | `cyl_shown` |
| `win_present_owed` | nothing to do: `cyl_next` offers the frame again when it is due |
| `gwl_win_repeat_tick`, `gwl_win_repeat_due_in` | nothing to do: repeats come from `cyl_next`; `CYL_NO_REPEAT` for a program that makes its own |
| `gwl_win_keys_forget` | `cyl_forget` |
| `gwl_win_keeps_ctrl` | `cyl_has(win, CYL_HAS_CTRL) == 0` |
| `gwl_win_outlives` | nothing to do: no desktop keeps the window of a program that ended well, and `CYL_STAYS` is 0 |
| `gwl_win_size_last` | `cyl_resize` before the last frame |
| a surface that asks for an alpha of its own | `CYL_PREMULTIPLIED`, on aethersafha only |

## What to look out for

- **Take `CYL_KEEP`** if the program draws only what changed. Each had one buffer whose pixels stayed; here there are two, and
  without the flag a fresh one holds the frame before the last. puka, thoth and jalwa need it. cyrius-doom does not: it
  draws everything.
- **The size is what `cyl_width` and `cyl_height` say after `cyl_open`**, not what was asked for: AGNOS without the memory of a
  graphics card has room for 2 MB of pixels.
- **A held key comes as value 2**, on aethersafha and on a desktop that repeats keys itself too. A question that a key answers
  is answered by 1 only. `cyl_forget` drops what was typed before, and the key that is still held stays a held one.
- **Ask for `cyl_pixels` once for each frame** and keep it no longer than that.
- **Coordinates may be negative** while a button is held and the pointer is outside.
- **The wheel** has `cyl_event_value` in 120ths of a detent and `cyl_event_px` in 256ths of a pixel, up is positive. thoth
  scrolls by pixels, puka by detents.
- **Keys** are `cyl_event_code` as they were. A release comes as well, with 0 for its value. The modifiers come with every
  event, so Shift and Ctrl need no latch.
- **aethersafha sends keys with Ctrl only to a program that asks.** `CYL_CHORDS` asks for all of them, `CYL_CLIPBOARD` for C, X, V
  and A. Ctrl with Tab, Q and F2 to F10 is the desktop's and never comes. `cyl_has(win, CYL_HAS_CTRL)` is right as soon as
  `cyl_open` has returned, and 0 on aethersafha up to 0.19.9: a program that shows its keys can then show others.
- **The window is made by `cyl_open` with `CYL_CHORDS`**, as with `CYL_THEME`, and not by the first frame. aethersafha waits 10
  seconds for that frame, so open it when there is something to draw.
- **The title on aethersafha** stands behind the desktop's own name for the program: "voyager: Example Domain". So say the page or the
  file with `cyl_set_title` and leave the program's name out, which Wayland needs in it: `cyl_on` tells which it is. The title
  of `cyl_open` is not shown there, because most programs give their own name.
- **No last frame for a program that ends.** aethersafha up to 0.19.8 left the window there with a mark until somebody closed it, and
  thoth said goodbye in it. After that the window goes with a program that ends well.
- **Honour `cyl_due` in a loop of your own**: a title that found no room goes out then, and AGNOS gets a buffer back. `cyl_next`
  does either.
- **`mmap` in the `stdlib` list** of the manifest: setu needs it on Linux, and the build only warns.
- **Several descriptors**, as puka has with its terminal: wait for `cyl_fd` and the others for `cyl_due` milliseconds, then
  call `cyl_next`. It never waits.

## Drawn by the graphics card

A program whose pictures are made there has a [window of its own kind](graphics-card.md), with the same events.
