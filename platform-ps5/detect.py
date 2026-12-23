# GridClash PS5 port: Godot platform for jailbroken PS5 homebrew (native title).
import os
import sys
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from SCons.Script.SConscript import SConsEnvironment


def get_name():
    return "PS5"


def can_build():
    return os.environ.get("PS5_PAYLOAD_SDK", "") != ""


def get_tools(env: "SConsEnvironment"):
    return ["cc", "c++", "ar", "link", "textfile", "zip"]


def get_opts():
    return []


def get_doc_classes():
    return []


def get_doc_path():
    return "doc_classes"


def get_flags():
    return {
        "arch": "x86_64",
        "target": "template_release",
        "supported": [],
    }


def configure(env: "SConsEnvironment"):
    sdk = os.environ["PS5_PAYLOAD_SDK"]
    pacbrew = os.environ["PS5_PACBREW"]
    gl = os.environ["PS5_OPENGL_SDK"]

    env["CC"] = sdk + "/bin/prospero-clang"
    env["CXX"] = sdk + "/bin/prospero-clang++"
    env["LINK"] = sdk + "/bin/prospero-clang++"
    env["AR"] = sdk + "/bin/prospero-ar"
    env["RANLIB"] = sdk + "/bin/prospero-ranlib"
    env["use_llvm"] = True
    env["PS5_SDK"] = sdk
    env["PS5_PACBREW"] = pacbrew
    env["PS5_GL"] = gl

    env.Append(CCFLAGS=["-fPIC", "-march=znver2"])
    env.Prepend(CPPPATH=["#platform/ps5"])
    env.Append(CPPPATH=[gl + "/include", pacbrew + "/include", pacbrew + "/include/SDL2"])
    env.Append(
        CPPDEFINES=[
            "UNIX_ENABLED",
            "PS5_ENABLED",
            "GLES3_ENABLED",
            "GLAD_ENABLED",
            "EGL_ENABLED",
            "EGL_STATIC",
            "NO_FCNTL",
            ("_GNU_SOURCE", 1),
        ]
    )
    env["builtin_pcre2_with_jit"] = False

    # Linking follows the SuperTuxKart PS5 port: own entry point and layout,
    # no default libraries, the PS5 system modules as stubs.
    here = os.path.dirname(os.path.abspath(__file__))
    rt = os.path.join(here, "runtime")
    wraps = [
        "malloc", "calloc", "realloc", "free", "posix_memalign", "malloc_usable_size",
        "getenv", "setenv", "putenv", "unsetenv", "getcwd", "chdir", "access", "realpath",
        "readlink", "pathconf", "system", "opendir", "readdir", "closedir",
        "sceKernelDebugOutText", "_Exit", "abort", "__assert", "pthread_create",
        "open", "_open", "ioctl", "printf", "vprintf", "puts", "putchar", "pipe", "socketpair", "socket",
    ]
    env.Append(
        LINKFLAGS=[
            "-fPIC",
            "-nostartfiles",
            "-nodefaultlibs",
            "-Wl,-e,_start",
            "-Wl,-T," + os.path.join(rt, "ps5-pie.ld"),
            "-Wl,--version-script=" + os.path.join(rt, "ps5-symbols.map"),
            "-Wl,-u,ps5_agc_gate2_run",
            "-Wl,--as-needed",
            "-Wl,-z,nodynamic-undefined-weak",
            "-L" + gl + "/lib",
            "-L" + pacbrew + "/lib",
        ]
        + ["-Wl,--wrap=" + w for w in wraps]
    )
    import subprocess

    builtins = (
        subprocess.check_output(["clang-18", "--print-resource-dir"]).decode().strip()
        + "/lib/linux/libclang_rt.builtins-x86_64.a"
    )
    sys_libs = [
        sdk + "/target/lib/libkernel.so",
        sdk + "/target/lib/libScePad.so",
        sdk + "/target/lib/libSceKeyboard.so",
        sdk + "/target/lib/libSceUserService.so",
        sdk + "/target/lib/libSceImeDialog.so",
        sdk + "/target/lib/libSceSysmodule.so",
        os.path.dirname(os.path.abspath(__file__)) + "/runtime/stubs/libSceCommonDialog.so",
        sdk + "/target/lib/libSceSystemService.so",
        sdk + "/target/lib/libSceVideoOut.so",
        sdk + "/target/lib/libSceAudioOut.so",
        sdk + "/target/lib/libSceNet.so",
        gl + "/lib/libSceAgc.so",
        gl + "/lib/libSceAgcDriver.so",
        sdk + "/target/lib/libSceLibcInternal.so",
    ]
    env.Append(
        LIBS=[
            env.File(pacbrew + "/lib/libSDL2.a"),
            env.File(pacbrew + "/lib/libiconv.a"),
            env.File(gl + "/lib/libPS5OpenGLCore33.a"),
        ]
        + [env.File(x) for x in sys_libs]
        + ["c++", "c++abi", "unwind", "c", env.File(builtins)]
    )
