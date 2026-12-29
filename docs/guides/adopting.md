# Moving an application over

For thoth, puka, jalwa and cyrius-doom, whose window code has the same shape. Read from their sources on 2026-12-28; none
was changed, and nothing below was tried in them.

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
| `gwl_win_keeps_ctrl`, `gwl_win_outlives` | `cyl_has(win, CYL_HAS_CTRL) == 0`, `cyl_has(win, CYL_STAYS)` |
| `gwl_win_size_last` | `cyl_resize` before the last frame |

## What to look out for

- **Take `CYL_KEEP`** if the program draws only what changed. Each had one buffer whose pixels stayed; here there are two, and
  without the flag a fresh one holds the frame before the last. puka, thoth and jalwa need it. cyrius-doom does not: it
  draws everything.
- **Ask for `cyl_pixels` once for each frame** and keep it no longer than that.
- **Coordinates may be negative** while a button is held and the pointer is outside.
- **The wheel** has `cyl_event_value` in 120ths of a detent and `cyl_event_px` in 256ths of a pixel, up is positive. thoth
  scrolls by pixels, puka by detents.
- **Keys** are `cyl_event_code` as they were. A release comes as well, with 0 for its value.
- **Several descriptors**, as puka has with its terminal: wait for `cyl_fd` and the others for `cyl_due` milliseconds, then
  call `cyl_next`. It never waits.

## What none of this gives

puka's `win_open` takes a `gpu_ctx`, and does nothing with it on Wayland. A way to hand over frames from the GPU is not here either: see the
[roadmap](../development/roadmap.md).
