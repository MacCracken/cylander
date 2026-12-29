# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/), and versions follow [SemVer](https://semver.org/).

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
