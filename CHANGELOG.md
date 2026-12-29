# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/), and versions follow [SemVer](https://semver.org/).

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
