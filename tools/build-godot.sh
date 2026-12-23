#!/usr/bin/env bash
cd /home/claude/ps5/godot
export PS5_PAYLOAD_SDK=/home/claude/ps5/ps5-native-app-boilerplate/.deps/native/ps5-payload-sdk
export PS5_PACBREW=/home/claude/ps5/ps5-native-app-boilerplate.latest/.deps/pacbrew/v0.40.2/sysroot/user/homebrew
export PS5_OPENGL_SDK=${PS5_OPENGL_SDK:-/home/claude/ps5/ps5-opengl/build/sdk/ps5-opengl-core33}
rm -f bin/godot.ps5.template_release.x86_64  # always relink (driver archive is not tracked)
exec scons platform=ps5 target=template_release arch=x86_64 -j2 -k disable_3d=yes disable_xr=yes vulkan=no d3d12=no metal=no accesskit=no sdl=no \
  modules_enabled_by_default=no module_gdscript_enabled=yes module_websocket_enabled=yes module_mbedtls_enabled=yes \
  module_ogg_enabled=yes module_vorbis_enabled=yes module_svg_enabled=yes module_jpg_enabled=yes module_webp_enabled=yes module_bcdec_enabled=yes \
  module_freetype_enabled=yes module_text_server_fb_enabled=yes lto=none debug_symbols=no disable_path_overrides=no "$@"
