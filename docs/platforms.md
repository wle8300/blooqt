# Platform verification

[Roadmap](../ROADMAP.md) · [Framework guide](../GUIDE.md) · [Languages](languages.md)

Only the Apple silicon Mac preview has local evidence so far. The [offscreen Metal sessions](benchmark/pooled.md) exercised Cabin on an M1. The [showcase checklist](../showcase/BETA.md) covers a separate Phase 7 workspace. Neither establishes support on a different device.

## First check on every port

Use the real [Counter](../examples/counter/app.blood) and generated interface. Link the target Blood artifact, call `ui_open`, draw with `ui_frame`, and deliver a press and release on **Add one** via `ui_input`. Check that the displayed count goes from 0 to 1 exactly once. Call `ui_close`, reopen and verify 0. Check each return and trap immediately on the calling thread.

After Counter passes, run the root examples and the [Preferences workflow](../ROADMAP.md#phase-10--a-complete-desktop-workflow). Compare layout and behavior across systems, allowing platform font differences. Test the packaged release on a clean machine with the required Qt plugins and runtime notices. A bundled shared library is a release dependency. Keep development watchers and hot reload out of release packages.

## Proposed targets

The starting configurations follow [Blood 0.0.28 targets](https://github.com/anomalyco/blood/blob/v0.0.28/docs/targets.md), its [native interface guide](https://github.com/anomalyco/blood/blob/v0.0.28/docs/guide/ffi.md) and [Qt 6.10 platforms](https://doc.qt.io/qt-6.10/supported-platforms.html). Recheck both toolchains before changing the pins.

| Target | First build to try | Evidence needed for the preview |
| --- | --- | --- |
| macOS 15+ on Apple silicon | Preserve the current static release and prove CMake alongside it | Run Counter through both builds. Check the existing offscreen Metal and software paths, keyboard, mouse, trackpad, VoiceOver and Voice Control. |
| Ubuntu 24.04 x86-64 | `linux-x64` static library | Run software CI and real desktop GPU tests. Package Qt and platform plugins. Verify Wayland and X11 separately on a clean install. Then test development reload with a `.so`. |
| Windows 11 x64 | Test the experimental `windows-x64` DLL with MSVC 2022 and an import library | Check exported symbols, runtime deployment, Unicode paths, mixed DPI and shortcuts. Launch without a developer PATH. |
| Android arm64-v8a | Package a Blood `android-arm64` shared library in an APK with a matching Qt/NDK kit, API 28 or later | Verify ABI loading, real touch, Back, soft keyboard, display insets, rotation and suspend/resume on hardware. |
| iOS 17.4+ arm64 | Build separate `ios-sim-arm64` and `ios-arm64` static libraries with Xcode | Record simulator and device results separately. Test safe areas, keyboard, VoiceOver, backgrounding and cancelled gestures. Keep reload disabled. |
| Browser experiment | Try [Qt for WebAssembly](https://doc.qt.io/qt-6.10/wasm.html) with a separate Blood `wasm32-unknown` module | Copy bounded events and drawing data between memories. Never exchange raw pointers. Measure download size, startup and input response for Counter before deciding whether to continue. |

## Evidence to record

For each configuration, record the revision, OS, hardware, toolchains, backend, commands and links to results. Use **pass**, **fail**, **unverified** or **inapplicable** independently for the build, Counter, software rendering, hardware rendering, clean package, keyboard, pointer, trackpad, physical touch, accessibility and development reload. Distinguish simulated events from physical devices and automated accessibility checks from live assistive technology. Missing hardware stays unverified.

For a blocked port, capture the smallest failing example, exact command, versions and next experiment. Update support claims only for verified configurations.
