# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/), and versions follow [SemVer](https://semver.org/).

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
