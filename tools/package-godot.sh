#!/usr/bin/env bash
# Packs the PS5 Godot build plus GridClash's PCK into a title folder.
set -euo pipefail
TID=${TID:-PPSA97310}
NAME=${NAME:-GridClash}
SDK=/home/claude/ps5/ps5-native-app-boilerplate/.deps/native/ps5-payload-sdk
GL=/home/claude/ps5/ps5-opengl/build/sdk/ps5-opengl-core33
TOOL=/home/claude/ps5/t8/build/host/ps5-native-tool
BIN=/home/claude/ps5/godot/bin/godot.ps5.template_release.x86_64
OUT=/home/claude/ps5/gcps5
# Link-only import for sceCommonDialogInitialize (the public SDK omits it; never shipped).
STUBS=/home/claude/ps5/godot/platform/ps5/runtime/stubs
"$SDK/bin/prospero-clang++" -std=c++20 -O2 -fno-exceptions -fno-rtti -fPIC -c "$STUBS/common_dialog.cpp" -o "$STUBS/common_dialog.o"
"$SDK/bin/prospero-lld" --shared -soname libSceCommonDialog.sprx -o "$STUBS/libSceCommonDialog.so" "$STUBS/common_dialog.o"
rm -rf "$OUT/$TID" && mkdir -p "$OUT/$TID/sce_sys" "$OUT/$TID/sce_module" "$OUT/build"
"$TOOL" link --in "$BIN" --out "$OUT/build/eboot.elf" --stub-dir "$SDK/target/lib" \
  --stub "$GL/lib/libSceAgc.so" --stub "$GL/lib/libSceAgcDriver.so" --stub "$STUBS/libSceCommonDialog.so" \
  --module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name eboot.elf
"$TOOL" self --sign --in "$OUT/build/eboot.elf" --out "$OUT/$TID/eboot.bin" --magic 0x1D3D154F
cp /home/claude/ps5/t8/runtime/libc.prx "$OUT/$TID/sce_module/libc.prx"
cp /home/claude/ps5/game.pck "$OUT/$TID/game.pck"
python3 - "$TID" "$NAME" "$OUT/$TID/sce_sys/param.json" <<'P'
import json, sys
tid, name, out = sys.argv[1:4]
d = json.load(open('/home/claude/ps5/refs/stk-ps5/sce_sys/param.json'))
d['titleId'] = tid; d['conceptId'] = tid[4:]
d['contentId'] = ('UP9000-%s_00-GRIDCLASHPS5' % tid).ljust(36, '0')[:36]
d['downloadDataSize'] = 256
d['localizedParameters']['en-US']['titleName'] = name
json.dump(d, open(out, 'w'), indent=2)
P
cp /home/claude/ps5/assets/icon0.png /home/claude/ps5/assets/pic0.dds /home/claude/ps5/assets/pic1.dds /home/claude/ps5/assets/snd0.at9 "$OUT/$TID/sce_sys/"
strings -n 6 "$OUT/build/eboot.elf" | grep -o "lib[A-Za-z0-9_]*\.prx" | sort -u | tr '\n' ' '; echo
cd "$OUT" && rm -f "$TID.zip" && zip -qr "$TID.zip" "$TID" && ls -la "$TID.zip"
