# Building medlib

The MED library is two C sources, medlib (`medlib_m13.c`) and medrec (`medrec_m13.c`), built into one static library.
It is 64-bit only (x86-64 or arm64): a 32-bit build stops at compile time.
The MED format and its specification: https://medformat.org

## Requirements

- **macOS** 12 or later: Apple's command line tools (`xcode-select --install`).
- **Linux**: clang, or gcc.
- **Windows** 10 or 11, x64: Visual Studio 2022 or its Build Tools, with *Desktop development with C++*.
  For clang-cl, also *C++ Clang tools for Windows*.

## Build

From the folder that holds the sources:

| platform | command | produces |
|---|---|---|
| macOS | `./build_medlib.sh` | `MacOS/libmed_m13_mac.a` (universal: x86_64 & arm64) |
| Linux | `./build_medlib.sh` | `Linux/libmed_m13_lin.a` |
| Windows | `build_medlib.bat` | `Windows\libmed_m13_win.lib` |

Options:

- `debug`: a debug build (`./build_medlib.sh debug`, `build_medlib.bat debug`).
- Windows: `build_medlib.bat clang` builds with clang-cl instead of cl. The script enters Visual Studio's x64
  environment itself, so any command prompt will do.
- macOS & Linux: `CC=gcc ./build_medlib.sh` picks another compiler (clang is the default).
  `CFLAGS=-fPIC ./build_medlib.sh` adds compiler flags. On Linux, use `-fPIC` when the library goes into a shared library.

If any step fails, the script stops with a message, leaves the previous library as it was, and exits with 1.

## Use

Compile your program with both the source folder and the platform folder on the include path (the platform folder holds
`targets_m13.h`, which selects the platform). Use the same compiler that built the library.

macOS:

```
clang -fms-extensions -Wno-microsoft-anon-tag -I<medlib> -I<medlib>/MacOS my_program.c \
      -L<medlib>/MacOS -lmed_m13_mac -framework Security -framework CoreFoundation
```

Linux (with gcc, leave out `-Wno-microsoft-anon-tag`):

```
clang -fms-extensions -Wno-microsoft-anon-tag -fsigned-char -I<medlib> -I<medlib>/Linux my_program.c \
      -L<medlib>/Linux -lmed_m13_lin -lm -lpthread
```

Windows, in an x64 developer prompt (cl, then clang-cl):

```
cl /nologo /std:c17 /experimental:c11atomics /MD /I<medlib> /I<medlib>\Windows my_program.c <medlib>\Windows\libmed_m13_win.lib
clang-cl /nologo /std:c17 /MD /clang:-Wno-microsoft-anon-tag /I<medlib> /I<medlib>\Windows my_program.c <medlib>\Windows\libmed_m13_win.lib
```

Notes:

- macOS: the library keeps session keys in the Keychain, so programs link the Security and CoreFoundation frameworks.
- Windows: the library uses the DLL C runtime (`/MD`), so build your program with `/MD` too. cl builds it without whole-program
  optimization (`/GL`, which would keep the building machine's folder paths in the library), so linking needs no `/LTCG`.
