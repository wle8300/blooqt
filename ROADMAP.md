# blooqt roadmap

[Quickstart](README.md) · [Languages](docs/languages.md) · [Platform checks](docs/platforms.md) · [Mac beta checklist](showcase/BETA.md)

**Goal** — Write one interface in Blood and use it with a keyboard, mouse, trackpad, touch or assistive technology. The shared Qt Quick host handles platform integration. App authors should need no QML, custom C++ or per-OS branches.

The [Phase 9 preview](GUIDE.md#keyboard-and-pointer-input) runs on Apple silicon. The separate [20-app showcase](showcase/README.md) still uses Phase 7. Phase 10 is next. The documentation and build work can proceed alongside input changes.

## Immediate priority — documentation in more languages

- [x] Add [12 quickstart translations](docs/languages.md) alongside English. Keep commands copyable and verify links, examples, pinned versions and source changes with [the documentation checker](tools/check-docs.py).
- [ ] **Next** — Translate [the framework guide](GUIDE.md), starting with setup, writing a screen, keyboard controls, hot reload and troubleshooting. Add the Preferences walkthrough as its features land.
- [ ] Follow with component and accessibility guidance, platform setup, the [20 workflows](showcase/README.md), [benchmark methodology](bench/README.md) and release guidance. Keep raw measurements, code and license originals shared.
- [ ] Run the checker in CI on documentation changes. Use a shared glossary and track review per page. Have fluent contributors test the instructions, including right-to-left reading order and left-to-right commands. Show the English page when a translation is missing. Expand coverage using reader requests and reviewer availability.

## Phase 9 — focus and control identity

[Verification results and offscreen commands](docs/phase9.md)

- [x] In [Signal Studio](tests/checks.hpp), [click Amplitude at 100%](docs/focus/click.png) and [press Left](docs/focus/left.png) without Tab. Amplitude becomes 99%, Frequency stays at 3 Hz and the ring appears. [Blood routing tests](framework/focus_tests.blood) cover the same interaction.
- [x] Primary press sets focus. Hover leaves it alone. Tab and Shift-Tab skip disabled controls. The [retained renderer](framework/retain.blood) tracks ring visibility. [Qt tests](tests/native_focus.hpp) cover outside release, lost grabs, deactivation, Escape and repeat cancellation.
- [x] [Stable IDs](framework/identity.blood) keep focus and capture through a reorder. The framework records names and roles, disables duplicate IDs and retires missing or disabled targets before another repeat or release. The development host reports conflicts.
- [x] [Sound preferences](examples/preferences/app.blood) has 12 local profiles, an enabled switch, a volume slider and Reset. [Tests](tests/preferences.hpp) exercise Studio by keyboard, mouse and simulated touch. Page keys, wheel steps and visible buttons move between two pages. Continuous scrolling and the Qt accessibility bridge remain in Phase 10.

## Phase 10 — a complete desktop workflow

Use the same Preferences source and local profiles on every target. Keep proportional touch layouts as the default for existing apps.

- [ ] **Layout and scrolling.** Opt into logical pixels. Switch between one pane at 480 × 640 and two at 1100 × 760. Check fractional scaling, legible text and touch targets. Clip painting and hit testing together, reveal keyboard focus and clamp offsets after filtering.
- [ ] **Input.** Extend the discrete wheel and keyboard paging controls to support continuous scrolling, precise trackpad movement, scrollbar dragging and touch panning. Respect Qt scroll direction and drag thresholds. A pan never activates a row, a slider can capture its drag and a touch produces one action. Pass unhandled events through.
- [ ] **Secondary actions.** Offer restore defaults by right-click, a keyboard command and a visible touch control. Escape dismisses the menu and restores focus.
- [ ] **Search.** Add a single-line field with Qt input methods, selection, clipboard, undo, Find and clear. Filter only committed text. Test composition, accents, emoji, deletion and recovery from no results. Editing keys must never move a slider.
- [ ] **Accessibility.** Expose each control through Qt with role, name, value, state, actions, focus and current screen bounds. Include editable text and selection. Update after scrolling, filtering or reflow. Route actions through the same Blood updates. Test the tree automatically, then verify VoiceOver and Voice Control separately.

**Desktop preview test** — Find Studio, change volume from 50, disable the profile, reset it to enabled at 50 and return to the list. Check each intermediate state and that other profiles are untouched. Complete this with keyboard only, mouse, trackpad and a screen reader. Repeat by touch using the list without typing. Resize or filter mid-interaction and verify identity throughout.

## Parallel work — portable builds

- [ ] Keep the existing Mac commands and start with Blood 0.0.28, Qt 6.10.2 and C++17. Add a CMake host with Qt imported targets and a repeatable Blood build. Generate the header and matching library together, track build inputs and isolate caches by target, toolchain and mode. Support Windows without Bash.
- [ ] Separate SDK setup, checksums, compiler flags, reduced motion, module loading and packaging from the core. Let Qt choose the graphics backend and log the result. Test ordinary scene graph rendering with Metal optimizations disabled. Check software and native GPU paths separately.
- [ ] Prove [Counter](examples/counter/app.blood) on macOS with both build paths. Then repeat the [Counter test and packaging checks](docs/platforms.md) on each target. Add working commands and CI jobs as each target passes. Development reload follows a working release package.

## Phase 11 — first portable preview

- [ ] Ship the same Preferences example on a clean Ubuntu 24.04 x86-64 system. Repeat the desktop workflow and verify Wayland and X11 independently.
- [ ] Then prioritize **Windows 11 x64 → Android arm64 → iOS arm64**. Track [each port](docs/platforms.md) independently. Evaluate WebAssembly with an interactive Counter and a measured go/no-go decision. Browser support remains exploratory.
- [ ] For embedded hardware, validate Cabin on a named target board with its actual GPU and physical controls before making device performance claims.

## Keep working throughout

- **Rendering.** Preserve Cabin, Signal Studio and Counter, reduced motion and hot reload. Compare retained and full rendering on the same backend. Use the [one-window offscreen benchmark](bench/README.md) with animations enabled for Mac GPU comparisons. Keep the Phase 7 snapshot and Phase 8 results. Investigate the outstanding [2% pooled fan GPU p99 increase](docs/benchmark/pooled.md) alongside frame maxima and paired runs.
- **Native interface.** Blood owns state, layout, hit testing and actions. Qt handles native events, composition, accessibility and drawing. Keep runtime handles on the GUI thread. Preserve input kinds 1–11 and `Event<Action>`. Use typed, length-bounded data for new events. Use one export list for the host and its generated header. Update loaders and the development ABI together. Keep historical benchmark exports versioned. Test invalid input, incompatible reloads and recovery.
- **Mac 1.0-beta.** Share the framework and host with the showcase or generate a synchronized copy with a drift check. Retain vector artwork, brush gestures, session restore, presentation controls and expanded Cabin and Signal Studio. Rehearse all 20 polished workflows on the target Mac before announcing. Preferences stays separate. New ports do not block this release.

Full document editing, docking, multi-window management and store submission are deferred.
