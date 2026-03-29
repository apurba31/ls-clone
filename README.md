# ls clone

Small POSIX **C11** practice implementation of directory listing: `opendir` / `readdir` / `closedir`, optional **`-l`** long format with `lstat`. See [DESIGN.md](DESIGN.md) for architecture notes.

## Requirements

- A POSIX environment with:
  - **C compiler** (`cc` or `gcc` or `clang`)
  - **GNU Make**
  - Standard headers: `dirent.h`, `sys/stat.h`, etc.

Works out of the box on **Linux**, **macOS**, and **Windows via WSL** or **MSYS2 UCRT64** (so `make` and `rm` behave like Unix).

## Clone

```bash
git clone <your-repo-url>
cd ls_clone
```

## Build

```bash
make clean
make all
```

This produces the `ls` executable in the project root.

## Test

```bash
make test
```

Runs `tests/test_ls` (creates temporary directories under the current working directory, then removes them).

## Run

From the project root after a successful build:

```bash
# List current directory (short: type letter + name)
./ls

# Long listing (mode, nlink, size, mtime, name)
./ls -l

# List a specific directory
./ls src
./ls -l include

# Multiple paths
./ls . src
```

Exit codes: **0** if every operand succeeded, **1** if any path failed, **2** for invalid options.

## Clean

```bash
make clean
```

Removes `ls`, object files, and the test binary.

## Windows (without WSL)

**Visual Studio / MSVC (`cl.exe`) does not build this project as written** (POSIX headers and `Makefile` assume a **GCC-class** toolchain: MinGW-w64, Clang in MSYS2, or **WSL**).

The `Makefile` sets **`CC ?= gcc` on Windows** so MinGW can find the driver. If you still see `CreateProcess ... cc ...` or `... gcc ...` **failed: The system cannot find the file specified**, no C compiler is on your **`PATH`**. Install one of the options below and **open a new terminal** (or Cursor) after changing environment variables.

Typical options:

1. **WSL** — open WSL, then:

   ```bash
   cd /mnt/d/ls_clone   # adjust drive/path
   make clean && make all && ./ls
   ```

2. **MSYS2 (native Windows `gcc`)** — install [MSYS2](https://www.msys2.org/), open **UCRT64**, then:

   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc make
   ```

   Add **`C:\msys64\ucrt64\bin`** to your user **PATH** (Settings → Environment Variables) so **PowerShell** finds `gcc.exe`, then:

   ```powershell
   cd d:\ls_clone
   gcc --version
   make clean
   make all
   .\ls.exe
   ```

   Or stay inside the **MSYS2 UCRT64** terminal (where `gcc` and `make` are already on `PATH`) and build from `/d/ls_clone`.

**Visual Studio Build Tools** ship **MSVC (`cl`)**, not MinGW **`gcc`**. They do not replace installing **gcc** (or using **WSL**) for this repository.

## CI

GitHub Actions runs `make all` and `make test` on every push and pull request (see [.github/workflows/ci.yml](.github/workflows/ci.yml)).
