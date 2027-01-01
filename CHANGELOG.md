# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/), and versions follow [SemVer](https://semver.org/).

## [0.5.0] - 2027-01-01

A window that the graphics card draws into, for kiran's games, and what a game needs besides: the pointer held in the window, and the
whole screen. A program that asks for none of it sees no difference, and has nothing of libwayland.

### Added
- **`dist/cylander-gpu.cyr`, a second bundle behind `dist/cylander.cyr`**: `cyl_gpu_open` opens a window without pixels, and
  `cyl_gpu_display` and `cyl_gpu_surface` are libwayland's `wl_display*` and `wl_surface*` of it, which mabda and soorat draw through. Every
  event and every other call is as with `cyl_open`. libwayland, 1.20 or later, is found in the running process and only carries the
  messages ([ADR 002](docs/adr/002-a-window-for-the-graphics-card.md), [guide](docs/guides/graphics-card.md)). `cyl_gpu_open_over` takes a
  connection that is there already
- `cyl_hold_pointer`, `cyl_pointer_held` and the event `CYL_EV_RELATIVE`: the pointer stays where it is, is not seen, and the program hears how
  far the mouse went. On Wayland by `zwp_pointer_constraints_v1` and `zwp_relative_pointer_v1`; `CYL_HAS_HOLD` for `cyl_has` says whether
  the desktop has them
- `cyl_set_fullscreen`, `cyl_fullscreen` and `CYL_HAS_FULLSCREEN`. A window that gives the screen back has the size from before
- Both are for the windows of `cyl_open` too, on Wayland. aethersafha has neither, and `cyl_has` says so
- `CYL_ERR_LIBRARY` when there is no C library in the process or no libwayland, and `CYL_ERR_NO_PIXELS` from `cyl_pixels` and `cyl_present` for
  a window that the card draws
- `programs/gpu.cyr`, drawn by the card through mabda, with a light for every key; `scripts/gpu-demo.sh` puts it together. In both
  demos M holds the pointer and F11 is the whole screen

### Changed
- `cyl_forget` drops a movement of the held mouse as well, as it drops a click
- The tests of keys, pointer and clipboard run for both kinds of window, and the demo in both has to say the same before libwayland's own
  desktop

## [0.4.1] - 2026-12-31

### Fixed
- A connection that `$WAYLAND_SOCKET` names was open in every program that the window's program started, which could then keep it
  after the window was gone. It is closed there now, like the one that cylander makes itself. puka's audit found it

## [0.4.0] - 2026-12-31

Keys with Ctrl, a title and a cursor on aethersafha. An aethersafha up to 0.19.9 has none of them and is sent nothing of it. On
Wayland nothing changes.

### Added
- `CYL_CHORDS` for `cyl_open`: the program has a use for every key with Ctrl. aethersafha sends them to such a window, all but
  Ctrl with Tab, Q and F2 to F10, which it keeps for itself. On Wayland they came already
- With it aethersafha says in every key event which of Ctrl, Shift, Alt and Super are held. A modifier that went down before the
  window had the keyboard is known from the first key on, and one whose release got lost on AGNOS is not held for good
- `cyl_set_title` and `cyl_set_cursor` work on aethersafha. The title stands behind the desktop's own name for the program, 128
  bytes of it at most. Both may be called before the first frame: the window then opens with them
- `cyl_has` with `CYL_HAS_CTRL`, `CYL_HAS_TITLE` and `CYL_HAS_CURSOR` is what the desktop itself says, on aethersafha too. It is
  known once the window is made, which `cyl_open` does with `CYL_CHORDS` or `CYL_THEME`, and the first frame without

### Changed
- ⚠ `CYL_STAYS` is 0 on aethersafha too, whichever version: after 0.19.8 it closes the window of a program that ends well. A
  program that draws a last frame for a window that stays, as thoth does, need not do so any more
- ⚠ With `CYL_CHORDS` the window is made by `cyl_open` and not by the first frame, as with `CYL_THEME`
- `cyl_close` tells aethersafha that the program is done with its window, so that it is not taken for a crash. An aethersafha
  up to 0.19.8 leaves the window there with its mark, as before
- On AGNOS the buffer that a new size replaced is kept for a quarter of a second, because the desktop may still be drawing it.
  `cyl_due` counts that, and a window that sleeps gives it back. It also goes when all 16 buffers of AGNOS are in use and a new size
  needs one, so that no window is smaller than it was asked to be because of it
- A title that the desktop has no room for goes out with a later `cyl_next`, and `cyl_due` counts that too
- ⚠ setu 0.11.0 → 0.13.0, which it needs. A consumer names setu itself, and its tag has to move too
- The title of `cyl_open` is still not sent to aethersafha: most programs give their own name, and the desktop has that

### Fixed
- After a full channel on AGNOS a Ctrl that was known only from the key it came with stayed held until the next key

## [0.3.0] - 2026-12-29

The desktop's theme. A program that does not ask for it sees no difference.

### Added
- `CYL_THEME` for `cyl_open`, and with it `cyl_theme`, the name of the theme that the desktop shows, one of rupa's, and the event `CYL_EV_THEME` when it changes.
  `CYL_HAS_THEME` for `cyl_has`. The name is there when `cyl_open` returns, so the first frame can have it
- On aethersafha by setu 0.11.0, from aethersafha 0.19.1 on. An older one, and Wayland, does not say: `cyl_theme` is `""`

### Changed
- setu 0.10.0 → 0.11.0
- ⚠ With `CYL_THEME` the window is made by `cyl_open` and not by the first frame, and aethersafha waits 10 seconds for that. Open it when there is something to draw

## [0.2.1] - 2026-12-29

What crab, puka, jalwa and thoth needed when their windows moved here. abacus, built with 0.2.0 before, needed no change.

### Fixed
- On AGNOS without the memory of a graphics card a window of more than 2 MB of pixels, 900 by 600 for one, was never seen: no
  buffer is that large there, and the frame was offered again and again. It opens smaller, in its shape. `cyl_resize` did
  so already
- On aethersafha a frame of more than 32 MB, which a screen beyond 4K asks for, ended the program on Linux. It is made
  smaller now, in its shape
- On AGNOS a key could repeat for good, and Shift stay down: a channel there holds 64 messages, drops the oldest when one more
  comes, and that may be the release. After a full channel every key is let go of, and the program gets the releases
- `cyl_forget` dropped a close and a new size with what had been typed. The close was then never told, and neither was that
  size. Both stay, and so does whether the window has the keyboard
- A desktop whose first word on the keyboard is that another window has it was not passed on. `CYL_EV_FOCUS` with 0 comes now
- A second press of a key that was not let go is a repeat, with 2 for its value, also after `cyl_forget`. A desktop that repeats
  keys itself gave fresh presses, and a held Enter could answer a question that it had opened
- On aethersafha a key, a size or the pointer of another surface was taken for this window's

### Added
- `CYL_PREMULTIPLIED` for `cyl_open`: the pixels have an alpha of their own. aethersafha then blends the window, on AGNOS with
  the graphics card's shader. crab asks for it. On Wayland it is passed over

## [0.2.0] - 2026-12-28

Copy and paste, on both desktops. A program that does not ask for it sees no difference.

### Added
- `CYL_CLIPBOARD` for `cyl_open`, and with it `cyl_copy`, `cyl_paste`, `cyl_can_paste`, the event `CYL_EV_PASTE` with `cyl_pasted`
  and `cyl_pasted_len`, and `CYL_HAS_CLIPBOARD` for `cyl_has`. Text, UTF-8, 64 KB at most
- On Wayland by `wl_data_device`. What was copied is there as long as the window is, as everywhere on Wayland
- On aethersafha by takhti 0.1.0, from aethersafha 0.18.6 on. The desktop keeps the text, and `cyl_close` waits up to a second
  until it has it
- Ctrl with C, X, V and A arrives on aethersafha as well, with `CYL_CTRL` in the event's modifiers

### Changed
- setu 0.10.0 (was 0.9.2), and takhti 0.1.0 is a dependency: a consumer declares both
- Descriptors that come with Wayland's messages are received and closed here. They were left to the system to close
- `cyl_due` can be a few milliseconds while a paste is on its way: a loop of one's own has to honour it

## [0.1.0] - 2026-12-28

The first version: a window on Wayland and on aethersafha behind one contract, so that thoth, puka, jalwa, cyrius-doom and
abacus need no Wayland client of their own. It is written anew from the protocols' XML, with what each of those four
clients had found out.

### Added
- `cyl_open`, `cyl_open_over`, `cyl_close`, and `cyl_error` with its text: on Wayland by the wire protocol, on AGNOS and
  with `$SETU_SOCKET` by setu 0.9.2.
- `cyl_next` and nine kinds of event, `cyl_wait`, `cyl_fd` and `cyl_due` for a loop with other things to wait for,
  `cyl_forget`.
- Every key by both its numbers, that of Linux and the USB HID usage, on either desktop: `cyl_keycode`, `cyl_usage`.
- Key repeat at the pace that the desktop names, and one repeat at most for a program that was busy.
- `cyl_pixels`, `cyl_present`, `cyl_present_part`, `cyl_shown`, `cyl_resize`, and `CYL_KEEP` for programs that draw only
  what changed.
- A frame drawn by the desktop (xdg-decoration), cursors by name (cursor-shape) and an arrow of our own without that.
- `cyl_has` for what a desktop lacks.
- `programs/demo.cyr`, and `scripts/interop.sh`, which runs it against libwayland-server.
