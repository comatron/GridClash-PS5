# GridClash for PS5 (homebrew)

Native PS5 homebrew build of **GridClash**, a top-down party car game: up to 8 cars on a shrinking
platform, ram each other off the edge, last one standing crosses the bridge.
More about the game: https://gridclash.org

- Local multiplayer with up to **4 DualSense controllers** on one console, the remaining seats are bots.
- Play alone against bots, offline.
- Online: invite friends with a 4-letter room code, or jump into the always-running **instant endless game**.
  Players on PC, Mac, Linux, Android and in the browser can join the same room.
- German and English.

> **Online play: EU server only.** Online matches run on a server in Germany. From America or Asia
> the lag is too high for a good game; local multiplayer and bots work everywhere.

**Note:** The very first launch after installing takes a little longer (shaders are compiled once); later launches are quick.

## Install
1. Download `PPSA97310.zip` from the latest release and unzip it.
2. Copy the `PPSA97310` folder to `/data/homebrew/` on the PS5 (FTP).
3. Set the permissions of the folder to **777, recursively** (FileZilla: right click, File permissions,
   "Recurse into subdirectories"). Without this the console refuses to start it (CE-107750-0).
4. ShadowMountPlus registers the title on the home screen. Or install it from ProsperoStore.

Tested on firmware 13.60 with etaHEN / kstuff and ShadowMountPlus.

## Controls
- D-pad or left stick left/right: steer
- Cross: gas (let go to roll and drift)
- Square: power-up (hold to drop it)
- Options: in-game menu (leave, music, ambience, effects, volume)

## How the port works
This repository holds the **PS5 port of the Godot 4.7 engine** used by the game, plus the build and
packaging scripts. The game itself (scripts, graphics, music, sounds) is not open source and is
shipped only as the packed data file `game.pck` inside the release ZIP. All rights to the game content
remain with Comatron.

- `platform-ps5/` is a Godot platform: copy it to `platform/ps5` of a Godot 4.7-stable tree and apply
  `godot-core.patch`.
- Graphics: **Vulkan through RADV** from [PS5_Vulkan](https://github.com/mihawk-99/ps5_vulkan) /
  PS5_Mesa (mihawk-99), linked into the binary. Godot runs its Mobile renderer on it; the screen is a
  `VK_KHR_display` surface (`rendering_context_driver_vulkan_ps5.cpp`). Up to 120 Hz where the console
  output supports it.
- Controllers (up to 4 DualSense) and audio through SDL2 from PacBrew.
- Startup code, memory layout and linking follow the
  [SuperTuxKart PS5 port](https://github.com/Marice/stk-ps5) and the native app boilerplate:
  own entry point, `-nodefaultlibs`, fake-signed SELF via `ps5-native-tool`.

## Building
`tools/build-godot-vk.sh` builds the engine (export template), `tools/package-godot-vk.sh` builds the
title folder and the ZIP. Both still use absolute paths of the build machine.

## Licence
The port (`platform-ps5/`, `tools/`) is GPL-3.0-or-later (see `LICENSE`), because it contains code
from the SuperTuxKart PS5 port and the ps5-native-app-boilerplate and links GPL-3.0 PS5_Vulkan / Mesa
code. Godot Engine is MIT-licensed. GridClash's game content is not covered by this licence.

This project is not affiliated with Sony Interactive Entertainment.
