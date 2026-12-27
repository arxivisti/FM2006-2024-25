# Building `fm2006_speedup.dll` from Source (v0.4.1.7 / v0.5.6)

## Requirements
- Python 3.10+
- Zig C++ compiler (`pip install ziglang`) targeting `x86-windows-gnu` (32-bit x86 PE DLL)
- Vendored `zlib-ng` (2.3.3) under `vendor/zlib_ng_src/` and prebuilt `mimalloc` object under `third_party/mimalloc_v2.1.7_x86.o`
- Clean Football Manager 2006 v6.0.2f72973 (`fm2006_2024.exe`)

## Build Command (HD 2D++ `F9` + Pixel 2.5D `F10` Bridge — Default)
```bash
python build_speedup_dll.py
python -m ziglang c++ -target x86-windows-gnu -std=c++17 -O2 -fno-exceptions -fno-rtti run_x86_tests.cpp -lkernel32 -o ..\run_x86_tests.exe
..\run_x86_tests.exe ..\fm2006_speedup.dll
```

Pass `--no-3d` to `build_speedup_dll.py` to compile out the Pixel 2.5D telemetry bridge (`-DFM2006_NO_3D_BUILD=1`).
The standalone 32-bit test suite executes all 167/167 unit, stress, isolation & negative tests.
