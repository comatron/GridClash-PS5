#!/usr/bin/env bash
# Packs the PS5 Godot build plus GridClash's PCK into a title folder.
set -euo pipefail
TID=${TID:-PPSA97310}
NAME=${NAME:-GridClash}
# Raise CONTENT_VERSION with every release (the console uses it to detect updates).
CONTENT_VERSION=${CONTENT_VERSION:-01.001.000}
MASTER_VERSION=${MASTER_VERSION:-01.01}
SDK=/home/claude/mihawk-99/ps5_vulkan/.deps/native/ps5-payload-sdk
TOOL=/home/claude/ps5/t8/build/host/ps5-native-tool
BIN=/home/claude/ps5/godot/bin/godot.ps5.template_release.x86_64.vk
OUT=/home/claude/ps5/gcps5
rm -rf "$OUT/$TID" && mkdir -p "$OUT/$TID/sce_sys" "$OUT/$TID/sce_module" "$OUT/build"
"$TOOL" link --in "$BIN" --out "$OUT/build/eboot.elf" --stub-dir "$SDK/target/lib" \
  --stub /home/claude/ps5/godot/platform/ps5/runtime/stubs/libSceAgc_vk.so --stub /home/claude/ps5/godot/platform/ps5/runtime/stubs/libSceAgcDriver_vk.so --stub /home/claude/ps5/godot/platform/ps5/runtime/stubs/libSceCommonDialog.so \
  --module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name eboot.elf
"$TOOL" self --sign --in "$OUT/build/eboot.elf" --out "$OUT/$TID/eboot.bin" --magic 0x1D3D154F
cp /home/claude/ps5/t8/runtime/libc.prx "$OUT/$TID/sce_module/libc.prx"
cp /home/claude/ps5/game.pck "$OUT/$TID/game.pck"
python3 - "$TID" "$NAME" "$OUT/$TID/sce_sys/param.json" "$CONTENT_VERSION" "$MASTER_VERSION" <<'P'
import json, sys
tid, name, out = sys.argv[1:4]
CONTENT_VERSION, MASTER_VERSION = sys.argv[4], sys.argv[5]
d = json.load(open('/home/claude/ps5/refs/stk-ps5/sce_sys/param.json'))
d['titleId'] = tid; d['conceptId'] = tid[4:]
d['contentId'] = ('UP9000-%s_00-GRIDCLASHPS5' % tid).ljust(36, '0')[:36]
d['downloadDataSize'] = 256
d['attribute3'] = 0x80040  # request 120 Hz (like PS5 vkQuake)
d['contentVersion'] = CONTENT_VERSION
d['masterVersion'] = MASTER_VERSION
d['localizedParameters']['en-US']['titleName'] = name
json.dump(d, open(out, 'w'), indent=2)
P
cp /home/claude/ps5/assets/icon0.png /home/claude/ps5/assets/pic0.dds /home/claude/ps5/assets/pic1.dds /home/claude/ps5/assets/snd0.at9 "$OUT/$TID/sce_sys/"
strings -n 6 "$OUT/build/eboot.elf" | grep -o "lib[A-Za-z0-9_]*\.prx" | sort -u | tr '\n' ' '; echo
cd "$OUT" && rm -f "$TID.zip" && zip -qr "$TID.zip" "$TID" && ls -la "$TID.zip"
