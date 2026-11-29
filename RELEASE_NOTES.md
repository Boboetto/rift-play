## Rift Play v0.4.2

**Full 3DoF head tracking for XR glasses**
- **360° anchoring**: the screen stays at its place in space all the way around you. When you look away it leaves your view, and when you turn back it reappears exactly where you left it. Before, it got stuck at the edge of the view.
- **Head tilt (roll)**: tilt your head and the screen stays level, rotated on the GPU by libplacebo with clean black edges.
- **Correct perspective**: the screen's edges are projected through the glasses' optics, so it moves naturally as you turn your head.
- **Smooth Follow** now also works across a full turn, and levels the tilt.

Includes v0.4.1 (built-in VITURE head tracking, automatic XR mode when the glasses are plugged in) and v0.4.0 (120 Hz Smooth presentation, OLED true black, burn-in protection, redesigned settings).

Update: download `RiftPlay-aarch64.flatpak` and run `flatpak install --user -y RiftPlay-aarch64.flatpak`. Your consoles and settings are kept.
