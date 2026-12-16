# Python bindings

The `kinoko` Python package runs Kinoko from Python: create a race, feed controller inputs frame by frame, and read the game's state (karts, items, objects, course data, timers). It's built from source with GCC on every platform.

## Requirements

- GCC 13.1 or newer
- CMake 3.15 or newer, and Ninja
- Python 3.10 or newer, with its development headers
- The game files Kinoko needs (see [Extracting Files](../../README.md#extracting-files))

### Linux

Debian and Ubuntu:

```bash
sudo apt install g++ cmake ninja-build python3-dev
```

Fedora:

```bash
sudo dnf install gcc-c++ cmake ninja-build python3-devel
```

Check `g++ --version`. If it's older than 13.1 (for example on Ubuntu 22.04 or Debian 12), install a newer GCC and point `CXX` at it when configuring, e.g. `CXX=g++-14`.

### macOS

macOS's `g++` is Apple clang, which Kinoko doesn't support. Install GCC with Homebrew:

```bash
xcode-select --install
brew install gcc cmake ninja
```

Then set `CXX=g++-15` (or whichever version Homebrew installed) when configuring. Any Python 3.10+ works, including Homebrew's and python.org's.

macOS builds aren't tested yet.

### Windows

Use [MSYS2](https://www.msys2.org/). In the **UCRT64** shell:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-python
```

The package only works with MSYS2's Python, the one used to build it. python.org's and the Microsoft Store's Python can't load it. The **MINGW64** shell works too, with `mingw-w64-x86_64-` packages instead.

## Building

From the repository root:

```bash
cmake -S . -B build/python -G Ninja -DCMAKE_BUILD_TYPE=Release -DKINOKO_BUILD_PYTHON=ON
cmake --build build/python
```

Add `CXX=...` in front of the first command if you need a specific compiler, and use a fresh build directory when changing it. The first build takes a minute or two; after that, `cmake --build build/python` only recompiles what changed.

This writes the package, with its type stubs, to `build/python/kinoko`. To use it, put `build/python` on `PYTHONPATH`:

```bash
export PYTHONPATH=$PWD/build/python
```

For completion in your editor, add the same directory to its Python search paths (e.g. `python.analysis.extraPaths` in VS Code).

## Usage

```python
import kinoko

kinoko.host.init()
system = kinoko.KHostSystem.create_instance()
```

The submodules are attributes of the package: use `kinoko.kart.KartObjectManager` rather than `from kinoko.kart import ...`, which isn't supported.

[examples/play_ghost.py](examples/play_ghost.py) replays a ghost file and checks that the race times match:

```bash
python bindings/python/examples/play_ghost.py --root out samples/bc-ng-rta-2-20-001.rkg
```

`--root` is the directory containing the extracted `Race` folder.

Game objects (singletons and everything their getters return) are only valid until `KHostSystem.reset()`, `KHostSystem.destroy_instance()` or `load_state()`. Get them again afterwards: using an old one reads freed memory.
