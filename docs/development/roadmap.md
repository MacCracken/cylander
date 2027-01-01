# Roadmap

## Not tried yet

- On AGNOS outside of QEMU, and on a Wayland desktop with a screen and a person at it. Hyprland without a screen is what the
  applications ran on.
- A window for the graphics card on a card that is not AMD's, whose driver may use the connection otherwise. That drivers read it from
  threads of their own is tested with one made for it.
- cyrius-doom, whose needs were only read from its source: [adopting.md](../guides/adopting.md).

## Missing

| What | What it needs |
|---|---|
| **Pictures and files in the clipboard**, and the selection by the middle button | A type beside the text; `zwp_primary_selection`; for aethersafha see takhti's roadmap |
| **A title bar on GNOME**, which offers no xdg-decoration | One drawn here, with `xdg_toplevel.move` and `.resize`. Until then the window has no frame there, and is moved with Super |
| **Scaled screens** | `wp_fractional_scale` and `wp_viewporter`. Until then the desktop enlarges the window, and a game's pictures are not as sharp as the screen |
| **Keyboards other than US** | Keys go by place. The letters on them are in the xkb keymap that Wayland sends and nobody here reads; setu sends none |
| **Input methods** | `text-input-v3`; nothing in setu |
| **The graphics card without libwayland** | `linux-dmabuf`, and a graphics library that draws into memory which can be given away; wgpu-native has no such call ([ADR 002](../adr/002-a-window-for-the-graphics-card.md)). On aethersafha setu's GPU buffers |
| **A window for the graphics card on aarch64** | Objects that can be linked, which cyrius makes for x86_64 only (6.7.24). The bundle compiles there, and says that it cannot |
| **Drag and drop, several outputs** | Asked for by nobody yet. The full screen is on whichever the desktop likes |
| Windows, macOS, X11 | A half of its own each, behind the same contract. Of these only X11 has a wire |

## To ask of setu

- For games: the pointer held in the window with how far the mouse goes, and the whole screen.
- A least size, the pointer leaving, a wheel in parts of a detent. What is held when the keyboard comes: it is known from the first
  key on, so a click before that has no Shift.
- To compile for Windows, even if all it does there is fail. Programs that have checks there must leave it out by a feature.
