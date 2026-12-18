#!/usr/bin/env bash
# GridClash PS5 test build, following the SuperTuxKart PS5 port's build path.
set -euo pipefail
cd "$(dirname "$0")"
SDK=/home/claude/ps5/ps5-native-app-boilerplate/.deps/native/ps5-payload-sdk
PB=/home/claude/ps5/ps5-native-app-boilerplate.latest/.deps/pacbrew/v0.40.2/sysroot/user/homebrew
GL=/home/claude/ps5/ps5-opengl/build/sdk/ps5-opengl-core33
TOOL=/home/claude/ps5/t8/build/host/ps5-native-tool
TID=PPSA97303
mkdir -p build
CF="-O2 -fPIC -I$GL/include -I$PB/include -I$PB/include/SDL2 -DGL_GLEXT_PROTOTYPES=1"
for f in main.c ps5-posix.c ps5-support.c ps5-heap.c gc-shims.c; do
  $SDK/bin/prospero-clang $CF -c $f -o build/${f%.*}.o
done
for f in ps5-crt.cpp ps5-cpp-runtime.cpp; do
  $SDK/bin/prospero-clang++ $CF -std=c++20 -fno-exceptions -fno-rtti -c $f -o build/${f%.*}.o
done
WRAPS=""
for s in malloc calloc realloc free posix_memalign malloc_usable_size getenv setenv putenv unsetenv \
  getcwd chdir access realpath readlink pathconf system opendir readdir closedir sceKernelDebugOutText \
  _Exit abort __assert pthread_create open _open ioctl printf vprintf puts putchar pipe socketpair socket; do
  WRAPS="$WRAPS -Wl,--wrap=$s"
done
SYS="$SDK/target/lib/libkernel.so $SDK/target/lib/libScePad.so $SDK/target/lib/libSceKeyboard.so \
 $SDK/target/lib/libSceUserService.so $SDK/target/lib/libSceImeDialog.so $SDK/target/lib/libSceSystemService.so \
 $SDK/target/lib/libSceVideoOut.so $SDK/target/lib/libSceAudioOut.so $GL/lib/libSceAgc.so $GL/lib/libSceAgcDriver.so"
$SDK/bin/prospero-clang++ -fPIC -nostartfiles -nodefaultlibs -Wl,-e,_start -Wl,-T,ps5-pie.ld \
  -Wl,--version-script=ps5-symbols.map -Wl,-u,ps5_agc_gate2_run $WRAPS -Wl,--as-needed -Wl,-z,nodynamic-undefined-weak \
  build/*.o -L$GL/lib -L$PB/lib $PB/lib/libSDL2.a $PB/lib/libiconv.a $GL/lib/libPS5OpenGLCore33.a $SYS $SDK/target/lib/libSceLibcInternal.so -lc++ -lc++abi -lunwind -lc $(clang-18 --print-resource-dir)/lib/linux/libclang_rt.builtins-x86_64.a \
  -Wl,--why-extract=build/why.txt -o build/gctest.elf
mkdir -p pkg/stubs
$TOOL link --in build/gctest.elf --out build/eboot.elf --stub-dir $SDK/target/lib \
  --stub $GL/lib/libSceAgc.so --stub $GL/lib/libSceAgcDriver.so \
  --module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name eboot.elf
rm -rf dist/$TID && mkdir -p dist/$TID/sce_sys dist/$TID/sce_module
$TOOL self --sign --in build/eboot.elf --out dist/$TID/eboot.bin --magic 0x1D3D154F
cp /home/claude/ps5/t8/runtime/libc.prx dist/$TID/sce_module/libc.prx
echo OK
