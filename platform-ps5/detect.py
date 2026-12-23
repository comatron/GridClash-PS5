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
    radv = os.environ.get("PS5_RADV_ARCHIVE", "")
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
        (rt + "/stubs/libSceAgc_vk.so") if (env["vulkan"] and radv) else (gl + "/lib/libSceAgc.so"),
        (rt + "/stubs/libSceAgcDriver_vk.so") if (env["vulkan"] and radv) else (gl + "/lib/libSceAgcDriver.so"),
        sdk + "/target/lib/libSceLibcInternal.so",
    ]
    radv = os.environ.get("PS5_RADV_ARCHIVE", "")
    if not (env["vulkan"] and radv):
        # OpenGL 3.3 through ps5-opengl (both Mesa builds cannot be linked together).
        env.Append(CPPDEFINES=["GLES3_ENABLED", "GLAD_ENABLED", "EGL_ENABLED", "EGL_STATIC"])
        env.Append(LINKFLAGS=["-Wl,-u,ps5_agc_gate2_run"])
        env.Append(LIBS=[env.File(gl + "/lib/libPS5OpenGLCore33.a")])
    if env["vulkan"] and radv:
        # Vulkan: RADV from PS5_Vulkan (Mihawk, GPL-3.0), linked into the title
        # the way PS5_Vulkan/tools/radv-link.sh does it.
        env.Append(CPPDEFINES=["VULKAN_ENABLED", "RD_ENABLED"])
        platform_lib = sdk + "/target/lib/libps5platform.a"
        env.Append(LINKFLAGS=["-Wl,--no-dynamic-linker", "-Wl,--whole-archive," + radv + ",--no-whole-archive", "-Wl,--wrap=fclose", "-Wl,--wrap=fflush"])
        own = set(wraps)
        names = """qsort_r mkstemps openlog popen pclose open_memstream __xuname __memset_chk regcomp regexec regfree
            regerror localtime_r newlocale freelocale strtod_l strtof_l dladdr utimensat localeconv_l strtoll_l
            strtoull_l strtold_l snprintf_l sscanf_l asprintf_l strcoll_l strxfrm_l strftime_l wcscoll_l wcsxfrm_l
            btowc_l wctob_l iswctype_l mbrlen_l mbrtowc_l mbsrtowcs_l mbsnrtowcs_l wcrtomb_l wcsnrtombs_l mbtowc_l
            ___mb_cur_max_l ___runetype_l ___tolower_l ___toupper_l __runes_for_locale catopen catgets catclose
            backtrace backtrace_symbols_fd __cxa_thread_atexit_impl arc4random arc4random_buf arc4random_uniform
            gmtime_r statvfs fstatvfs futimens clock_nanosleep getaddrinfo freeaddrinfo if_nameindex if_freenameindex
            fdopendir rewinddir dirfd nl_langinfo nl_langinfo_l getpwuid_r posix_fallocate openat unlinkat fchmodat
            fstatat mkdirat renameat memfd_create localeconv strcasestr mkstemp link symlink""".split()
        import subprocess as sp
        defined = sp.run([sdk + "/bin/llvm-nm", "--defined-only", platform_lib], capture_output=True, text=True).stdout
        for n in names:
            if n not in own and (" T ps5_" + n + "\n") in defined:
                env.Append(LINKFLAGS=["-Wl,--defsym=" + n + "=ps5_" + n])
        env.Append(LIBS=[env.File(platform_lib)])
    else:
        env["vulkan"] = False

    env.Append(
        LIBS=[
            env.File(pacbrew + "/lib/libSDL2.a"),
            env.File(pacbrew + "/lib/libiconv.a"),
        ]
        + [env.File(x) for x in sys_libs]
        + ["c++", "c++abi", "unwind", "c", env.File(builtins)]
    )
