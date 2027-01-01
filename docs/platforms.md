# Platform verification

[Roadmap](../ROADMAP.md) · [Framework guide](../GUIDE.md) · [Languages](languages.md)

## Phase 11 results

Use the [build and verification commands](phase11.md) with Blood 0.0.28, Qt 6.10.2 and a C++17 compiler. The [workflow](../.github/workflows/portable.yml) uses one runner per OS. Each runner shares the pinned SDK across [independent builds](../tools/ci-app.sh) of Counter and Preferences. The [Ubuntu Counter](https://github.com/wle8300/blooqt/actions/runs/53198179794/job/164738956718) and [Preferences](https://github.com/wle8300/blooqt/actions/runs/53198179794/job/164738956482) logs record the results at `5bf0519`.

| System | Checks passed | Still unverified |
| --- | --- | --- |
| Apple M1, macOS 26.5, Apple Clang 21 | 60 native Blood tests. Counter, Preferences, Cabin and Signal Studio each passed offscreen software, Metal and Metal with the platform optimizations disabled (12/12). Counter produced identical software images through the original and CMake builds. Signed Counter and Preferences bundles captured frames. The Mac hot reload suite passed for all four apps. | Physical input and live VoiceOver and Voice Control on these builds. |
| Ubuntu 24.04 x86-64, GCC 13.3 | 60 native Blood tests. Counter and Preferences passed offscreen software and OpenGL with Mesa llvmpipe on X11 (Xvfb) and Wayland (Weston). Release packages passed relocation checks on both displays and an offscreen test in a clean Ubuntu 24.04 container. | Physical Linux GPU, live desktop input, screen reader and Linux hot reload. |

The Metal test verifies command submission and texture readback on the M1. The two Metal configurations can rasterize dial labels differently in Cabin. Compare retained and full rendering within the same configuration. See the [earlier benchmark](benchmark/pooled.md) for timing data.

The Ubuntu tests exercise native Qt platform plugins. Mesa llvmpipe runs on the CPU. CI requires the strict GPU test to reject it. The [hardware instructions](phase11.md#linux-display-and-package-checks) describe how to repeat the check on a GPU-equipped host.

The Preferences tests synthesize keyboard, pointer, wheel and touch events and inspect Qt accessibility state and notifications. The [showcase checklist](../showcase/BETA.md) covers a separate Phase 7 workspace.

## First check on every port

Use the real [Counter](../examples/counter/app.blood) and generated interface. Link the target Blood artifact, call `ui_open`, draw with `ui_frame`, and deliver a press and release on **Add one** via `ui_input`. Check that the displayed count goes from 0 to 1 exactly once. Call `ui_close`, reopen and verify 0. Check each return and trap immediately on the calling thread.

After Counter passes, run the root examples and the [Preferences workflow](../ROADMAP.md#phase-10--a-complete-desktop-workflow). Compare layout and behavior across systems, allowing platform font differences. Test the packaged release on a clean machine with the required Qt plugins and runtime notices. A bundled shared library is a release dependency. Keep development watchers and hot reload out of release packages.

## Targets and next checks

The starting configurations follow [Blood 0.0.28 targets](https://github.com/anomalyco/blood/blob/v0.0.28/docs/targets.md), its [native interface guide](https://github.com/anomalyco/blood/blob/v0.0.28/docs/guide/ffi.md) and [Qt 6.10 platforms](https://doc.qt.io/qt-6.10/supported-platforms.html). Recheck both toolchains before changing the pins.

| Target | Build | Next checks |
| --- | --- | --- |
| macOS 15+ on Apple silicon | Mac launchers and CMake with a static Blood library | Check keyboard, mouse, trackpad, VoiceOver and Voice Control in live sessions. |
| Ubuntu 24.04 x86-64 | `linux-x64` static library | Record the physical GPU and driver on Wayland and X11. Check a live desktop and development reload with a `.so`. |
| Windows 11 x64 | Test the experimental `windows-x64` DLL with MSVC 2022 and an import library | Check exported symbols, runtime deployment, Unicode paths, mixed DPI and shortcuts. Launch without a developer PATH. |
| Android arm64-v8a | Package a Blood `android-arm64` shared library in an APK with a matching Qt/NDK kit, API 28 or later | Verify ABI loading, real touch, Back, soft keyboard, display insets, rotation and suspend/resume on hardware. |
| iOS 17.4+ arm64 | Build separate `ios-sim-arm64` and `ios-arm64` static libraries with Xcode | Record simulator and device results separately. Test safe areas, keyboard, VoiceOver, backgrounding and cancelled gestures. Keep reload disabled. |
| Browser experiment | Try [Qt for WebAssembly](https://doc.qt.io/qt-6.10/wasm.html) with a separate Blood `wasm32-unknown` module | Copy bounded events and drawing data between memories. Never exchange raw pointers. Measure download size, startup and input response for Counter before deciding whether to continue. |

## Evidence to record

For each configuration, record the revision, OS, hardware, toolchains, backend, commands and links to results. Use **pass**, **fail**, **unverified** or **inapplicable** independently for the build, Counter, software rendering, hardware rendering, clean package, keyboard, pointer, trackpad, physical touch, accessibility and development reload. Distinguish simulated events from physical devices and automated accessibility checks from live assistive technology. Missing hardware stays unverified.

For a blocked port, capture the smallest failing example, exact command, versions and next experiment. Update support claims only for verified configurations.
