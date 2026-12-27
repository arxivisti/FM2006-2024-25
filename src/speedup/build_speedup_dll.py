"""
Build script for 32-bit (x86) fm2006_speedup.dll using bundled ziglang (Clang/LLVM)
and official SIMD zlib-ng 2.3.3 (ZLIB_COMPAT=1, SSE2/SSSE3/SSE4.1/SSE4.2/AVX2/PCLMULQDQ
runtime CPUID dispatch).
"""

import os
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

SRC_DIR    = os.path.dirname(os.path.abspath(__file__))
WORK_DIR   = os.path.dirname(SRC_DIR)
ZNG_DIR    = os.path.join(SRC_DIR, "vendor", "zlib_ng_src")
BUILD_DIR  = os.path.join(SRC_DIR, "build")
GEN_INC    = os.path.join(BUILD_DIR, "inc")
OBJ_DIR    = os.path.join(BUILD_DIR, "obj")
OUT_DLL    = os.path.join(WORK_DIR, "fm2006_speedup.dll")

# 0. Optional sanity-verify DATABASE::clear (0x00A04860) exit instruction when FM2006_EXE is provided
FM_EXE = os.environ.get("FM2006_EXE", "")
if FM_EXE and os.path.isfile(FM_EXE):
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    raw = open(FM_EXE, "rb").read()
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    off = 0x00A04860 - 0x00400000
    rets = []
    for ins in md.disasm(raw[off:off+8192], 0x00A04860):
        if ins.mnemonic.startswith("ret"):
            rets.append(f"0x{ins.address:08X}: {ins.mnemonic} {ins.op_str}")
        if ins.bytes == b"\xcc":
            break
    print("DATABASE::clear (0x00A04860) ret(s):", rets)
    assert all("ret " not in r or r.endswith("ret ") for r in rets) or any(r.strip().endswith("ret") for r in rets), \
        f"Unexpected ret in DATABASE::clear: {rets}"

os.makedirs(GEN_INC, exist_ok=True)
os.makedirs(OBJ_DIR, exist_ok=True)

# 1. Generate zlib-ng compat headers (ZLIB_COMPAT=1, unprefixed standard zlib API inside DLL)
zlib_h = open(os.path.join(ZNG_DIR, "zlib.h.in"), "r", encoding="utf-8").read()
zlib_h = zlib_h.replace("@ZLIB_SYMBOL_PREFIX@", "")
open(os.path.join(GEN_INC, "zlib.h"), "w", encoding="utf-8", newline="\n").write(zlib_h)

shutil.copyfile(os.path.join(ZNG_DIR, "zconf.h.in"), os.path.join(GEN_INC, "zconf.h"))
shutil.copyfile(os.path.join(ZNG_DIR, "zlib_name_mangling.h.empty"),
                os.path.join(GEN_INC, "zlib_name_mangling.h"))

# 2. Common compiler flags for 32-bit x86 Windows GNU (LLVM/Clang via ziglang)
COMMON_DEFS = [
    "-DZLIB_COMPAT",
    "-DWITH_OPTIM",
    "-DWITH_NEW_STRATEGIES",
    "-DWITH_GZFILEOP=0",
    "-DHAVE_BUILTIN_CTZ",
    "-DHAVE_BUILTIN_CTZLL",
    "-DHAVE_ATTRIBUTE_ALIGNED",
    "-DX86_FEATURES",
    "-DX86_SSE2",
    "-DX86_SSSE3",
    "-DX86_SSE41",
    "-DX86_SSE42",
    "-DX86_AVX2",
    "-DX86_PCLMULQDQ_CRC",
    "-DX86_HAVE_XSAVE_INTRIN",
    "-DHAVE_CPUID_GNU",
    "-DNDEBUG",
    "-D_WIN32",
]

BASE_CFLAGS = [
    sys.executable, "-m", "ziglang", "cc",
    "-target", "x86-windows-gnu",
    "-O3",
    "-fno-asynchronous-unwind-tables",
    "-fno-ident",
    f"-I{GEN_INC}",
    f"-I{ZNG_DIR}",
    "-Wno-unused-function",
    "-Wno-unused-parameter",
] + COMMON_DEFS

# 3. Source list with exact per-file SIMD ISA flags (for safe runtime CPUID dispatch!)
CORE_SRCS = [
    ("adler32.c", []),
    ("compress.c", []),
    ("cpu_features.c", []),
    ("crc32.c", []),
    ("crc32_braid_comb.c", []),
    ("deflate.c", []),
    ("deflate_fast.c", []),
    ("deflate_huff.c", []),
    ("deflate_medium.c", []),
    ("deflate_quick.c", []),
    ("deflate_rle.c", []),
    ("deflate_slow.c", []),
    ("deflate_stored.c", []),
    ("functable.c", []),
    ("inflate.c", []),
    ("inftrees.c", []),
    ("insert_string.c", []),
    ("insert_string_roll.c", []),
    ("trees.c", []),
    ("uncompr.c", []),
    ("zutil.c", []),
    # Generic fallbacks
    ("arch/generic/adler32_c.c", []),
    ("arch/generic/adler32_fold_c.c", []),
    ("arch/generic/chunkset_c.c", []),
    ("arch/generic/compare256_c.c", []),
    ("arch/generic/crc32_braid_c.c", []),
    ("arch/generic/crc32_chorba_c.c", []),
    ("arch/generic/crc32_fold_c.c", []),
    ("arch/generic/slide_hash_c.c", []),
    # x86 Runtime CPUID + SIMD kernels (SSE2 / SSSE3 / SSE4.1 / SSE4.2 / AVX2 / PCLMULQDQ)
    ("arch/x86/x86_features.c", ["-mxsave"]),
    ("arch/x86/chunkset_sse2.c", ["-msse2"]),
    ("arch/x86/compare256_sse2.c", ["-msse2"]),
    ("arch/x86/slide_hash_sse2.c", ["-msse2"]),
    ("arch/x86/chorba_sse2.c", ["-msse2"]),
    ("arch/x86/adler32_ssse3.c", ["-mssse3"]),
    ("arch/x86/chunkset_ssse3.c", ["-mssse3"]),
    ("arch/x86/chorba_sse41.c", ["-msse4.1"]),
    ("arch/x86/adler32_sse42.c", ["-msse4.2"]),
    ("arch/x86/adler32_avx2.c", ["-mavx2"]),
    ("arch/x86/chunkset_avx2.c", ["-mavx2"]),
    ("arch/x86/compare256_avx2.c", ["-mavx2"]),
    ("arch/x86/slide_hash_avx2.c", ["-mavx2"]),
    ("arch/x86/crc32_pclmulqdq.c", ["-mpclmul", "-msse4.1"]),
]

def compile_c(item):
    rel, extra = item
    src = os.path.join(ZNG_DIR, rel.replace("/", os.sep))
    obj = os.path.join(OBJ_DIR, rel.replace("/", "_").replace(".c", ".o"))
    if os.path.isfile(obj) and os.path.getmtime(obj) >= os.path.getmtime(src) and "--rebuild" not in sys.argv[1:]:
        return obj
    cmd = BASE_CFLAGS + extra + ["-c", src, "-o", obj]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"Compile failed for {rel}:\n{res.stderr}\n{res.stdout}")
    return obj

print(f"Compiling {len(CORE_SRCS)} zlib-ng 2.3.3 x86 SIMD translation units...")
with ThreadPoolExecutor(max_workers=8) as ex:
    objs = list(ex.map(compile_c, CORE_SRCS))
print(f"  [OK] Compiled {len(objs)} zlib-ng object files.")

# 4. Compile fm2006_speedup.cpp (no libstdc++ / no exceptions / no RTTI!)
#    Default for v0.4.1.7 / v0.5.6+: HD 2D++ (F9) + Pixel 2.5D Match Viewer (F10) enabled!
#    Pass --no-3d to compile out the Match3D/Pixel25D telemetry bridge (-DFM2006_NO_3D_BUILD=1).
no_3d = ("--no-3d" in sys.argv[1:])
extra_cpp_defs = ["-DFM2006_NO_3D_BUILD=1"] if no_3d else []
print(f"  [MODE] {'HD 2D++ ONLY (FM2006_NO_3D_BUILD=1)' if no_3d else 'HD 2D++ (F9) + Pixel 2.5D (F10) telemetry bridge'}")
cpp_obj = os.path.join(OBJ_DIR, "fm2006_speedup.o")
cpp_cmd = [
    sys.executable, "-m", "ziglang", "c++",
    "-target", "x86-windows-gnu",
    "-std=c++17", "-O3", "-msse2",
    "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fno-asynchronous-unwind-tables", "-fno-ident",
    f"-I{GEN_INC}",
] + extra_cpp_defs + [
    "-c", os.path.join(SRC_DIR, "fm2006_speedup.cpp"),
    "-o", cpp_obj,
]
res = subprocess.run(cpp_cmd, capture_output=True, text=True)
if res.returncode != 0:
    print("C++ compile error:\n", res.stderr, res.stdout)
    sys.exit(1)
print("  [OK] Compiled fm2006_speedup.cpp.")

# 5. Link 32-bit self-contained DLL (zero external GCC/MinGW runtime DLLs!)
#    Includes prebuilt mimalloc v2.1.7 x86 object for memory_mod.h (v28+).
MIMALLOC_OBJ = os.path.join(SRC_DIR, "third_party", "mimalloc_v2.1.7_x86.o")
extra_objs = [MIMALLOC_OBJ] if os.path.isfile(MIMALLOC_OBJ) else []
link_cmd = [
    sys.executable, "-m", "ziglang", "cc",
    "-target", "x86-windows-gnu",
    "-shared", "-O3",
    "-Wl,--gc-sections",
    "-Wl,--strip-all",
    cpp_obj,
] + objs + extra_objs + ["-lkernel32", "-ladvapi32", "-lbcrypt", "-lpsapi", "-o", OUT_DLL]

res = subprocess.run(link_cmd, capture_output=True, text=True)
if res.returncode != 0:
    print("Link error:\n", res.stderr, res.stdout)
    sys.exit(1)

sz = os.path.getsize(OUT_DLL)
print(f"  [OK] Linked {OUT_DLL} ({sz:,} bytes)")
