# Roadmap

## Not tried yet

- On AGNOS, on aethersafha, and on a Wayland desktop with a screen. Hyprland 0.57 has no way to run without a seat, so the
  check is against libwayland-server.
- The applications themselves. Their needs were read from their sources: [adopting.md](../guides/adopting.md).

## Missing

| What | What it needs |
|---|---|
| **Pictures and files in the clipboard**, and the selection by the middle button | A type beside the text; `zwp_primary_selection`; for aethersafha see takhti's roadmap |
| **A title bar on GNOME**, which offers no xdg-decoration | One drawn here, with `xdg_toplevel.move` and `.resize`. Until then the window has no frame there, and is moved with Super |
| **Scaled screens** | `wp_fractional_scale` and `wp_viewporter`. Until then the desktop enlarges the window |
| **Keyboards other than US** | Keys go by place. The letters on them are in the xkb keymap that Wayland sends and nobody here reads; setu sends none |
| **Input methods** | `text-input-v3`; nothing in setu |
| **Frames from the GPU** | `linux-dmabuf`, or setu's GPU buffers. Every frame here is memory |
| **Drag and drop, full screen, several outputs** | Asked for by nobody yet |
| Windows, macOS, X11 | A half of its own each, behind the same contract. Of these only X11 has a wire |

## To ask of setu

- The other keys while Ctrl is held, a title, a least size, the pointer leaving, cursors, a wheel in parts of a detent.
- To compile for Windows, even if all it does there is fail. Programs that have checks there must leave it out by a feature.
