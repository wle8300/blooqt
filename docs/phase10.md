# Phase 10 verification

[Framework guide](../GUIDE.md#try-preferences-with-the-keyboard) · [Preferences](../examples/preferences/app.blood) · [Roadmap](../ROADMAP.md)

The Apple silicon preview uses Blood 0.0.28 and Qt 6.10.2. Tests ran on Apple M1 with macOS 26.5. Qt delivered input to private offscreen test instances. The [Metal runner](../tests/metal.hpp) renders to a texture and rejects any native window handle or visible window. Clipboard tests use Qt’s isolated offscreen clipboard.

## Sound preferences

Search for Studio and raise the volume from 50% to 51%. Disable Studio, tab past its disabled slider and press Reset. Studio returns to 50% and enabled. Cinema keeps its previous setting throughout. The profiles are local examples and leave system audio alone.

![Studio selected with the volume slider at 51 percent](desktop/studio.png)

| Compact list | Compact editor |
| --- | --- |
| ![Profiles on a narrow screen](desktop/compact.png) | ![Studio on a narrow screen](desktop/compact-editor.png) |

[Precise scrolling](desktop/scroll.png) · [Context menu](desktop/menu.png) · [No search results](desktop/empty.png)

## Automated results

| Check | Result |
| --- | --- |
| Native Blood | 60 tests passed. Type checking and lint passed with zero findings. |
| [Scrolling and input](../framework/desktop_tests.blood) | Fractional offsets, clipped hit regions, focus reveal, pan cancellation, slider capture, filtering, resizing and menu ownership passed. A focused scrollbar changes the viewport without activating a row. |
| [Qt interaction](../tests/preferences.hpp) | Keyboard, mouse, wheel, synthetic trackpad deltas and simulated touch passed. Restoring a different row left the current selection and its volume intact. A held press could not follow a disappearing control into the compact layout. |
| [Single-line editing](../tests/editor.hpp) | Preedit, commit, replacement, selection, copy, cut, paste, undo, redo, accented characters and joined emoji passed. [Adapter tests](../tests/checks.hpp) rejected invalid UTF-8, wrong field IDs, oversized input, short buffers and stale handles. |
| [Qt accessibility](../tests/accessibility.hpp) | All four apps exposed distinct named controls. The Preferences test followed the window and pane to live children, edited text, changed a slider, activated a switch, used a menu, revealed a row and resized. It checked focus, value, text, selection, location, state, creation, removal and reorder notifications. The test received all expected events. |
| [Cabin](../cabin/app.blood) | Driver exposed 20.5 °C in 0.5 °C steps. Setting the accessible value to 19.5 updated the displayed temperature. The selected fan level identified itself as Fan speed 3. |
| [Clipping](../tests/clip.hpp) | Nested clips, empty clips, label changes and moving boundaries matched full software renders at 100%, 125%, 150% and 200%. Retained scene tests checked that changed children preserve unaffected siblings. |
| Rendering | Cabin, Signal Studio, Counter and Preferences passed offscreen software and Metal checks. All four passed full layout and redraw on software at 125%. Preferences also passed full redraw on Metal at 125%. |
| [Hot reload](../tests/hot.sh) | All four apps preserved edited state. Syntax, schema, native header and development ABI failures recovered. The duplicate ID diagnostic fired. |
| [Cabin comparison](../bench/README.md) | The current implementation matched the archived Phase 8 build on 92 frames per backend, with zero changed pixels on both software and Metal. This is an untimed visual regression check. |
| Packaging | All four local version 0.10 app bundles passed signature checks and produced offscreen snapshots. They use ad hoc signatures for local development. |

## Reproduce offscreen

Run from the repository root after bootstrap. Use the same SDK and compiler for the baseline and working tree. Each Metal test uses one private Qt Quick scene. The optional capture directory receives six Preferences screenshots.

```sh
source tools/env.sh
blood check
blood lint
blood test --engine native
for app in preferences cabin gallery counter; do
    ./build.sh "$app" --test
    QT_SCALE_FACTOR=1.25 BQT_FULL_LAYOUT=1 BQT_FULL_REDRAW=1 ./build.sh "$app" --test
    ./build.sh "$app" --gpu-test
    ./build.sh "$app"
    ./Run.command "$app" --check
done
BQT_DESKTOP_DIR="$PWD/build/desktop" ./build.sh preferences --test
QT_SCALE_FACTOR=1.25 BQT_FULL_LAYOUT=1 BQT_FULL_REDRAW=1 ./build.sh preferences --gpu-test
./tests/hot.sh
./bench/run.sh --verify-current
./bench/run.sh --verify-current-metal
python3 -B tools/check-docs.py
```

## Live checks still needed

The automated client uses Qt’s public accessibility interfaces. VoiceOver and Voice Control were left off during verification. A live platform session is still needed to check macOS speech, command matching and focus handoff.

- With VoiceOver, find the search field by name, type Studio, select the result and listen for the volume, selected profile and enabled state. Adjust the slider, disable Studio, reset and return to the list. Confirm that the disabled slider is skipped and the new value is announced.
- With Voice Control, target Search profiles, Enable Studio and Reset by name. Confirm that the active menu takes priority over controls beneath it. Check focus after Escape and after resizing.
- Repeat with a physical trackpad, a touchscreen and a live input method. Check natural scrolling, composition and the drag threshold on the target hardware.

The preview supports one visible search field, uniform-height scrolling rows and one secondary command per context menu. Rows remain in the layout for keyboard and assistive navigation. The separate 20-app showcase still runs its Phase 7 framework.
