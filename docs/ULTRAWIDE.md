# Ultrawide and controller settings

Open Advanced Options and activate the binding selector until it shows
**Ultrawide / Gamepads**. The value column cycles backward and the Next
column cycles forward. Apply saves the change to the PC section of
`pc-settings.ini`. HUD position updates immediately. Restart for other changes.

| Setting | Values |
| --- | --- |
| WideMode | 0 centers 16:9, 1 widens in the renderer, 2 widens the guest camera (default), 3 adds 12.5% horizontal visibility margin |
| CornerHUD | 0 centered, 1 original margins at each edge, 2 tight corners |
| PadDriver | 0 automatic, 1 XInput only, 2 DirectInput only |

A legacy CornerHUD value from `ultrawide.ini` is used until saved in PC settings.
Back up PC settings before downgrading because older builds reject unknown keys.

At 3440x1440 the centered 2560x1440 region retains its scale. The guest camera
path adjusts a matching perspective projection after construction. The worker
checks its aspect to avoid applying expansion twice. Look for
`[WIDE CAMERA] expanded guest projection` in `build/dx8-live.log`.
Other visibility tests can still hide objects. Check both edges at maximum
zoom-out in Camera and Extra modes against Renderer mode.

HUD placement uses projected bounds. Check powers, portraits, level, currency
and potion counts, including when XP text is visible. Menus and static art
may retain side bars. To disable relocation select Center.

Auto uses free Xbox slots for DirectInput devices. Use XInput only with a
virtual Xbox pad if inputs appear twice. DirectInput adds standard controller
input for Sony and generic pads. Button layouts vary. Force feedback on this
path, touchpad gestures, motion controls and adaptive triggers are unsupported.
