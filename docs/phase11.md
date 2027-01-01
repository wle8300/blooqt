# Build blooqt with CMake

Build the same Blood application and Qt Quick host on Ubuntu 24.04 x86-64 or Apple silicon macOS 15+. The native build produces a C++17 executable with a static Blood library and shared Qt libraries. The install step creates a relocatable Linux directory or a local Mac app bundle. The [20-app showcase](../showcase/README.md) has its own Mac build.

## Prepare the host

Use a native shell with CMake 3.22+, Python 3.8+, Ninja, curl and a C++17 compiler. Run these commands in the repository root.

### Ubuntu 24.04 x86-64

```sh
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build clang llvm libarchive-tools python3 curl ca-certificates \
  libgl-dev libegl-dev libxkbcommon-dev libvulkan-dev \
  xauth xvfb weston $(cat tools/ubuntu-runtime.txt)
```

The [runtime list](../tools/ubuntu-runtime.txt) covers system libraries and fonts for the packaged app. Xvfb and Weston provide private displays for testing. Real graphics acceleration requires a working driver and access to a GPU.

### Apple silicon

Install the Apple command line tools, CMake and Ninja. The existing `./bootstrap.sh` and `./build.sh counter --test` commands still work. Use the CMake steps below to test the same code as Linux.

## Build Counter

Choose a private SDK directory outside the checkout. Keep it for subsequent builds and use the same shell for these examples. The [installer](../tools/fetch-sdk.py) verifies SHA-256 hashes for Blood 0.0.28 and Qt 6.10.2 before extraction. Keep separate SDK directories for different operating systems.

```sh
export BLOOQT_SDK="$(mktemp -d)"
python3 tools/fetch-sdk.py --prefix "$BLOOQT_SDK"
cmake -S . -B build/counter -G Ninja -DCMAKE_BUILD_TYPE=Release -DBLOOQT_APP=counter
cmake --build build/counter --parallel 2
ctest --test-dir build/counter -V
cmake --install build/counter --prefix "$PWD/build/package-counter"
```

If you already have a complete Qt SDK and Blood, pass `-DCMAKE_PREFIX_PATH=/path/to/qt -DBLOOD_EXECUTABLE=/path/to/blood` instead. The original Mac cache with selected frameworks needs a new bootstrap to supply the Qt CMake files. Delete only a disposable build directory or choose a new one when changing SDKs.

The software test selects the offscreen Qt platform. It checks the C interface directly. Pressing **Add one** keeps the count at zero, releasing increments it once, and a newly opened instance starts at zero. It then tests pointer and keyboard actions, frame capture and accessibility. Failures return a nonzero process status.

For a manual session run `build/package-counter/bin/blooqt-counter` on Linux or launch `build/package-counter/blooqt-counter.app` on macOS. The app uses Qt's default graphics backend and logs the active platform and renderer. The Mac bundle is signed locally for development.

## Exercise Preferences and the graphics backend

Select `counter`, `preferences`, `cabin` or `gallery` with `BLOOQT_APP`. Use a separate build directory per app. This example builds the [Preferences workflow](../GUIDE.md#try-preferences-with-the-keyboard) with both software and Qt Rendering Hardware Interface (RHI) checks.

```sh
cmake -S . -B build/preferences -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBLOOQT_APP=preferences -DBLOOQT_TEST_RHI=ON
cmake --build build/preferences --parallel 2
ctest --test-dir build/preferences -V -R '^software$'
cmake --install build/preferences --prefix "$PWD/build/package-preferences"
```

### Linux display and package checks

```sh
tools/test-linux-package.sh "$PWD/build/package-preferences" preferences
tools/test-linux-displays.sh "$PWD/build/preferences" "$PWD/build/package-preferences" preferences
```

The first command copies the installed tree to a new path, clears the development environment, checks Qt and ICU resolution and captures a release frame. The second starts private X11 and Wayland displays and runs the OpenGL input and rendering checks on each. It forces Mesa software rendering and verifies that the physical GPU check rejects it. The standalone clipboard test runs only on the isolated Qt offscreen platform.

To verify a physical GPU, run the following from a GPU-equipped Linux session with its native driver. Use `wayland` on Wayland and `xcb` on X11. Test each separately.

```sh
cmake -S . -B build/preferences -DBLOOQT_REQUIRE_HARDWARE=ON
cmake --build build/preferences --parallel 2
QT_QPA_PLATFORM=wayland ctest --test-dir build/preferences -V -R '^rhi$' --no-tests=error
```

### Mac Metal checks

```sh
cmake -S . -B build/preferences -DBLOOQT_REQUIRE_HARDWARE=ON
cmake --build build/preferences --parallel 2
ctest --test-dir build/preferences -V
```

The Metal tests render into a private texture through a single `QQuickRenderControl` per test. A second pass disables the Metal-specific clear and layer optimizations. Tests do not activate Cocoa windows or send global input.

For both systems inspect the `BQT_RENDER` line. The RHI checks require actual submitted rendering, native geometry, text and readable pixels. The strict mode also requires a recognized hardware model. It rejects known software and virtual renderers and unrecognized device names. This check relies on driver identification. It does not measure display latency. Use a separate build directory for software Mesa tests or turn off `BLOOQT_REQUIRE_HARDWARE` before running them.

## What gets rebuilt

The [Blood rule](../cmake/Blood.cmake) tracks the app, framework, adapter, export list, compiler and build helper. It stages an isolated workspace and emits `app.h` and `app.a` together. A failed compiler invocation cannot supply a new header paired with the previous archive. Target, compiler hash, app and configuration identify the output directory. Repeating a build with unchanged sources reuses both files. Each generation uses a private temporary database outside the Git checkout.

Use `-DBUILD_TESTING=OFF` for a release-only host. Only the release and its runtime dependencies are installed. Hot reload still uses the Mac development launcher. See [platform verification](platforms.md) for the current evidence and outstanding checks.
