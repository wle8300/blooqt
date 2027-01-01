# Phase 9 verification

[Keyboard guide](../GUIDE.md#keyboard-and-pointer-input) · [Preferences source](../examples/preferences/app.blood) · [Roadmap](../ROADMAP.md)

Tested on Apple M1 with macOS 26.5, Qt 6.10.2 and Blood 0.0.28. Qt delivered input to the test instances on the offscreen platform. The [Metal tests](../tests/metal.hpp) use a private texture and reject a visible window or a native window handle.

## Signal Studio

At the Phase 8 baseline, Left after a click left Amplitude at 100%. In Phase 9 the same action changes Amplitude to 99% without Tab. Frequency stays at 3 Hz. The test checks pixels around the thumb for the keyboard indicator, then moves the pointer to Frequency and verifies the next arrow still controls Amplitude.

| Click at 100% | Press Left once |
| --- | --- |
| ![Amplitude at 100%, Frequency at 3 Hz](focus/click.png) | ![Focus ring on Amplitude at 99%, Frequency still at 3 Hz](focus/left.png) |

## Results

| Check | Observed result |
| --- | --- |
| Native Blood | 50 tests passed. Type checks and lint passed. |
| [Identity and retained layout](../framework/focus_tests.blood) | Focus and capture followed a reorder. Removal, disablement and duplicate IDs prevented a late release or repeat. Swapping enabled states and changing ring visibility invalidated cached drawing. |
| [Cabin](../tests/native_focus.hpp) | Repeat stopped on release, Escape, lost grab, focus loss, deactivation and reaching a limit. [Retained and full layout](../tests/retained.hpp) matched over 1,500 randomized frames. |
| [Preferences](../tests/preferences.hpp) | Keyboard, mouse and simulated touch selected Studio, changed volume, disabled the profile and restored it to enabled at 50%. Cinema kept its independent value. Wheel and pixel deltas paged the list. |
| All four root apps | Cabin, Signal Studio, Counter and Preferences passed on software and Metal. Full software redraws at 125% scaling passed. Ad hoc signed release bundles rendered offscreen. |
| [Hot reload](../tests/hot.sh) | All four apps kept edited state. Rejected syntax, schema, header and module version changes recovered. The development host reported duplicate ID 42 in a disposable fixture. |
| [Animated Cabin audit](../bench/README.md#check-the-current-checkout-against-phase-8) | On each backend all 92 frames matched the archived Phase 8 build, including drawing commands, text and pixels. These were untimed comparisons. |
| [Quickstarts](languages.md) | All 12 translations passed automated checks for links, code, versions and source changes. Fluent review remains open. |

## Reproduce without opening desktop windows

After [setup](../GUIDE.md#try-it), run from the repository root on a Mac with Metal access.

```sh
set -e
for app in cabin gallery counter preferences; do
    ./build.sh "$app" --test
    QT_SCALE_FACTOR=1.25 BQT_FULL_LAYOUT=1 BQT_FULL_REDRAW=1 ./build.sh "$app" --test
    ./build.sh "$app" --gpu-test
    ./build.sh "$app"
    ./Run.command "$app" --check
done
BQT_FOCUS_DIR=build/focus ./build.sh gallery --test
./tests/hot.sh
./bench/run.sh --verify-current
./bench/run.sh --verify-current-metal
python3 -B tools/check-docs.py
```

The controls use local sample data. Physical touch, trackpad gestures, assistive technology and other platforms still need separate checks. Preferences uses discrete paging. Continuous scrolling, search and Qt accessibility integration are scheduled for Phase 10. The separate 20-app showcase still uses its Phase 7 framework.
