# blooqt roadmap

[Quickstart](README.md) · [Languages](docs/languages.md) · [Platform checks](docs/platforms.md) · [Mac beta checklist](showcase/BETA.md)

**Goal** — Write one interface in Blood and use it with a keyboard, mouse, trackpad, touch or assistive technology. The shared Qt Quick host handles platform integration. App authors should need no QML, custom C++ or per-OS branches.

The [Phase 11 preview](docs/phase11.md) builds on Apple silicon macOS and Ubuntu 24.04 x86-64. The separate [20-app showcase](showcase/README.md) still uses Phase 7 on macOS. See [platform verification](docs/platforms.md) for the tested devices and outstanding checks.

## Immediate priority — documentation in more languages

- [x] Add [12 quickstart translations](docs/languages.md) alongside English. Keep commands copyable and verify links, examples, pinned versions and source changes with [the documentation checker](tools/check-docs.py).
- [ ] **Next** — Translate [the framework guide](GUIDE.md), starting with setup, writing a screen, keyboard controls, hot reload and troubleshooting. Add the Preferences walkthrough as its features land.
- [ ] Follow with component and accessibility guidance, platform setup, the [20 workflows](showcase/README.md), [benchmark methodology](bench/README.md) and release guidance. Keep raw measurements, code and license originals shared.
- [x] Run the checker in [CI](.github/workflows/portable.yml) on documentation changes.
- [ ] Use a shared glossary and track review per page. Have fluent contributors test the instructions, including right-to-left reading order and left-to-right commands. Show the English page when a translation is missing. Expand coverage using reader requests and reviewer availability.

## Phase 9 — focus and control identity

[Verification results and offscreen commands](docs/phase9.md)

- [x] In [Signal Studio](tests/checks.hpp), [click Amplitude at 100%](docs/focus/click.png) and [press Left](docs/focus/left.png) without Tab. Amplitude becomes 99%, Frequency stays at 3 Hz and the ring appears. [Blood routing tests](framework/focus_tests.blood) cover the same interaction.
- [x] Primary press sets focus. Hover leaves it alone. Tab and Shift-Tab skip disabled controls. The [retained renderer](framework/retain.blood) tracks ring visibility. [Qt tests](tests/native_focus.hpp) cover outside release, lost grabs, deactivation, Escape and repeat cancellation.
- [x] [Stable IDs](framework/identity.blood) keep focus and capture through a reorder. The framework records names and roles, disables duplicate IDs and retires missing or disabled targets before another repeat or release. The development host reports conflicts.
- [x] [Sound preferences](examples/preferences/app.blood) has 12 local profiles, an enabled switch, a volume slider and Reset. [Tests](tests/preferences.hpp) exercise Studio by keyboard, mouse and simulated touch. Phase 9 introduced discrete paging. Phase 10 replaces the two pages with a continuous list.

## Phase 10 — a complete desktop workflow

[Verification results and screenshots](docs/phase10.md) · [Keyboard walkthrough](GUIDE.md#try-preferences-with-the-keyboard)

- [x] **Layout.** [Preferences](examples/preferences/app.blood) uses logical pixels and one pane at 480 × 640 or two at 1100 × 760. Existing apps keep proportional layouts. Painting, hit testing and accessible bounds use the same viewport.
- [x] **Scrolling.** [Viewport input](framework/desktop.blood) supports precise pixel deltas, wheel steps, thumb drags, keyboard paging and touch panning. Tab reveals offscreen controls. Filtering clamps the scroll position.
- [x] **Secondary actions.** Right-click, Menu or Shift+F10 opens Restore defaults on a row or its volume slider. Escape returns focus. A visible Reset button supports touch.
- [x] **Search.** Find, selection, clipboard, undo and input methods operate on a single line. Unicode composition remains separate from the committed filter. [Tests](tests/editor.hpp) cover accents, joined emoji and invalid edits.
- [x] **Qt accessibility.** The [bridge](host/accessibility.hpp) exposes control names, roles, states, values, text, selection, screen coordinates and actions. [Automated checks](tests/accessibility.hpp) follow Studio through edits, resets, filtering and reflow, including retired targets and change notifications.
- [ ] **Native verification.** Run the [same workflow](docs/phase10.md#live-checks-still-needed) with macOS VoiceOver, Voice Control, physical trackpad, touch hardware and a live input method. Record what the user hears and whether focus returns to the expected control.

## Phase 11 — first portable preview

[Build guide](docs/phase11.md) · [Platform results](docs/platforms.md) · [Cross-platform CI](.github/workflows/portable.yml)

- [x] Build the C++17 host with CMake and Qt 6.10.2 imported targets. Generate the Blood 0.0.28 header and static archive together. Track inputs and isolate generated files by target, compiler, app and mode.
- [x] Preserve the Mac launchers. Compare Counter through both build paths and test software and offscreen Metal with platform optimizations enabled and disabled.
- [x] Build and package Counter and Preferences for Ubuntu 24.04 x86-64. Test the desktop workflow on X11 and Wayland separately. Check the relocated release in a clean Ubuntu container.
- [x] Run native Blood tests, Qt software tests and package checks on macOS and Ubuntu in CI. Report the active backend. Reject CPU rendering when a physical GPU is required.
- [ ] Run the strict GPU checks on a physical Ubuntu desktop. Test the packaged apps with real input devices and assistive technology. Add Linux development reload with a shared library.
- [ ] Prioritize **Windows 11 x64 → Android arm64 → iOS arm64**. Support a Windows build without Bash. Track [each port](docs/platforms.md) independently. Evaluate WebAssembly with an interactive Counter and a measured go/no-go decision. Browser support remains exploratory.
- [ ] For embedded hardware, validate Cabin on a named target board with its actual GPU and physical controls before making device performance claims.

## Keep working throughout

- **Rendering.** Preserve Cabin, Signal Studio and Counter, reduced motion and hot reload. Compare retained and full rendering on the same backend. Use the [one-window offscreen benchmark](bench/README.md) with animations enabled for Mac GPU comparisons. Keep the Phase 7 snapshot and Phase 8 results. Investigate the outstanding [2% pooled fan GPU p99 increase](docs/benchmark/pooled.md) alongside frame maxima and paired runs.
- **Native interface.** Blood owns state, layout, hit testing and actions. Qt handles native events, composition, accessibility and drawing. Keep runtime handles on the GUI thread. Preserve input kinds 1–11 and `Event<Action>`. Use typed, length-bounded data for new events. Use one export list for the host and its generated header. Update loaders and the development ABI together. Keep historical benchmark exports versioned. Test invalid input, incompatible reloads and recovery.
- **Mac 1.0-beta.** Share the framework and host with the showcase or generate a synchronized copy with a drift check. Retain vector artwork, brush gestures, session restore, presentation controls and expanded Cabin and Signal Studio. Rehearse all 20 polished workflows on the target Mac before announcing. Preferences stays separate. New ports do not block this release.

Full document editing, docking, multi-window management and store submission are deferred.
