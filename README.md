# GridClash for PS5 (homebrew)

Native PS5 homebrew build of **GridClash**, a top-down party car game: up to 8 cars on a shrinking
platform, ram each other off the edge, last one standing crosses the bridge.
More about the game: https://gridclash.org

This repository holds the **PS5 port of the Godot 4.7 engine** used by the game, plus the build and
packaging scripts. The game itself (scripts, graphics, music, sounds) is not open source and is
shipped only as the packed data file `game.pck` inside the release ZIP. All rights to the game content
remain with Comatron.

> Status: early test build. Requires a jailbroken PS5 (tested target: firmware 13.60) with
> KStuff and ShadowMountPlus.

> **Online play: EU server only.** Online matches (invite code, instant endless game) run on a server
> in Germany. From America or Asia the lag is too high for a good game; local multiplayer (up to
> 4 DualSense controllers) and bots work everywhere.

## How the port works
- `platform-ps5/` is a Godot platform (copy to `platform/ps5` of a Godot 4.7-stable tree and apply
  `godot-core.patch`).
- Graphics: OpenGL 3.3 core through EGL from the [PS5 OpenGL SDK](https://github.com/blackbearreloaded/ps5-opengl)
  (Mesa on AGC); Godot runs its Compatibility renderer on it.
- Controllers (up to 4 DualSense) and audio through SDL2 from PacBrew.
- Startup code, memory layout and linking follow the
  [SuperTuxKart PS5 port](https://github.com/Marice/stk-ps5) and the native app boilerplate:
  own entry point, `-nodefaultlibs`, no `libkernel_web`, fake-signed SELF via `ps5-native-tool`.

## Building
See `tools/build-godot.sh` (engine) and `tools/package-godot.sh` (title folder). Both currently use
absolute paths of the build machine and are being cleaned up.

## Installing (manual)
Copy the title folder to `/data/homebrew/` and make sure its files are readable by the title
(with FTP, set permissions 777 recursively; otherwise the console answers CE-107750-0).
ShadowMountPlus registers the title on the home screen.

## Licence
The port (`platform-ps5/`, `tools/`, `examples/`) is GPL-3.0-or-later (see `LICENSE`), because it
contains code from the SuperTuxKart PS5 port and the ps5-native-app-boilerplate and links the
GPL-3.0 PS5 OpenGL SDK. Godot Engine is MIT-licensed. GridClash's game content is not covered by
this licence.

This project is not affiliated with Sony Interactive Entertainment.
