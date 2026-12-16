## Rift Play v0.6.1

**Green band on 720p streams**
- The earlier fix was in a code path the app doesn't use by default, so it never ran. Rows below the picture are now cut on every frame, whichever decoder is used.
- The log now has one `Decoded frame` line with the size the decoder delivers and the rows that were cut. If you still see a band, please attach it to an issue.

**HDR is back (experimental)**
- New **HDR** switch in *Settings → Streaming*, off by default. PS5 only, and HDR has to be on in the PS5's settings. HDR streams are decoded on the CPU, because the hardware decoding path only handles 8-bit video.
- The ARM build now includes gamescope's Vulkan layer, which HDR needs in Steam Game Mode. HDR on the Retroid Pocket 6 also depends on ArmadaOS, so update it first. On screens without HDR the picture is converted to SDR.

Neither change has been confirmed on a Retroid Pocket 6 yet. If Game Mode misbehaves, add `DISABLE_GAMESCOPE_WSI=1 %command%` to Rift Play's launch options in Steam.

Update: download `RiftPlay-aarch64.flatpak` and run `flatpak install --user -y RiftPlay-aarch64.flatpak`. Your consoles and settings are kept.

---

## Rift Play v0.6.0 (included)

**Simple settings, made for the controller**
- In the section list, use Up/Down to pick a section, **A** to open it and **B** to go back. B in the list closes the settings.
- Only what you need is left: **Streaming**, **Display & XR**, **Consoles**, **Remote Play**, **Accounts**.
- **Streaming presets**: one for home Wi-Fi and one for away from home (internet or mobile data), from **Maximum Quality** to **Maximum Performance**. Defaults: Optimal at home, Maximum Performance away.

**Lower latency, no green band**
- 720p streams are decoded on the RP6's CPU cores, which skips the hardware decoder's frame queue and adds no delay. That also removes the green band at the bottom of 720p streams, which came from the Qualcomm decoder's 720p frame layout. 1080p stays on the hardware decoder.
- Maximum Performance (720p, 8 Mbps, upscaled to 1080p on the GPU) is made for playing over a phone hotspot.

**3D fixed**
- New **3D Side-by-Side** switch, in Display & XR and in the quick bar. In Game Mode the screen stayed at 1920x1080, so the glasses showed each half of the normal picture to one eye. Now each eye gets its own full view: squeezed into its half on a 1920x1080 output, at full resolution when the output really is 3840x1080.

**HDR**
- The HDR options are gone: the RP6 has no HDR output in this setup. Keep HDR on on the PS5, which converts the picture to SDR for Remote Play by itself. If you had picked an HDR codec, it's switched back to H.265.

## Rift Play v0.5.2 (included)

**DualSense lightbar driven by the game, in Game Mode too**
- The lightbar shows exactly what the game sends, like on the PS5 (for example red and blue flashing during a police chase). Rift Play adds no effects of its own.
- If Steam Input is holding the controller, the colour is sent to the DualSense directly, the same way as the adaptive triggers.

**Cleaner HD haptics**
- The console's legacy rumble is no longer sent to the DualSense on top of the HD haptics (directly or through Steam's virtual pad). The game's vibration comes through on its own, without a generic buzz mixed in.
- Tip: when you play with a DualSense, set the RP6's own controls to **Xbox** in ArmadaOS. Leave them on DualSense when you play with the RP6 alone.

## Rift Play v0.5.0 (included)

**DualSense, every feature, also in Game Mode**
- **Game Mode now gets the real DualSense.** Before, Steam Input hid it behind a virtual pad with no adaptive triggers, HD haptics, gyro, touchpad or lightbar. Rift Play now uses the controller directly and leaves out Steam's duplicate. Nothing to set up.
- **HD haptics over Bluetooth**: real voice-coil haptics from the PS5, not rumble emulation. You can connect the DualSense wirelessly and keep the USB-C port for VITURE glasses.
- **Adaptive triggers** pass every effect the game sends unchanged (multi-level resistance, weapon triggers, vibrating triggers). They're also sent directly to the controller if Steam is holding on to it.

**Fixed**
- **Green band at the bottom with 720p streams**: the RP6's hardware decoder adds padding rows to each frame, which are now trimmed.

## Rift Play v0.4.3 (included)

**Quick bar that actually opens**
- Swipe in from the **top or the bottom** edge of the screen while streaming. It now also works when gamescope (Game Mode) delivers the touchscreen as a mouse, the most likely reason the swipe did nothing before. The starting area is larger too.
- New **Menu** button (the full stream menu) and **Exit** button (ends the stream) in the quick bar.
- No controller shortcut is involved, so nothing you press in a game can open it by accident.

**3D side-by-side for XR glasses**
- Switch the glasses to 3D mode (3840x1080) and the virtual screen gets real stereo depth: each eye gets its own view at full 1080p, with parallax that places the screen at a distance. Head tracking works the same way.
- *Settings → Display & XR*: **3D Depth** and **3D Distance**. There's also a **3D** button in the quick bar.

Note: PlayStation Remote Play streams at up to 1080p 60 fps. 4K isn't offered by the console over Remote Play.

## Rift Play v0.4.2 (included)

**Full 3DoF head tracking for XR glasses**
- **360° anchoring**: the screen stays at its place in space all the way around you. When you look away it leaves your view, and when you turn back it reappears exactly where you left it. Before, it got stuck at the edge of the view.
- **Head tilt (roll)**: tilt your head and the screen stays level, rotated on the GPU by libplacebo with clean black edges.
- **Correct perspective**: the screen's edges are projected through the glasses' optics, so it moves naturally as you turn your head.
- **Smooth Follow** now also works across a full turn, and levels the tilt.

Includes v0.4.1 (built-in VITURE head tracking, automatic XR mode when the glasses are plugged in) and v0.4.0 (120 Hz Smooth presentation, OLED true black, burn-in protection, redesigned settings).

Update: download `RiftPlay-aarch64.flatpak` and run `flatpak install --user -y RiftPlay-aarch64.flatpak`. Your consoles and settings are kept.
