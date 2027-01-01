# blooqt · Framework guide

[Quickstart in other languages](docs/languages.md) · [Roadmap](ROADMAP.md) · [Platform checks](docs/platforms.md)

Build a Qt Quick app in Blood. The app owns its state, views, layout and input actions. A shared C++17 host opens the native window and renders the drawing commands. There are no QML source files or code generation steps for QML.

## Try it

Use the [CMake guide](docs/phase11.md) for Ubuntu 24.04 x86-64 and Apple silicon macOS. It covers the SDK, Counter and Preferences, software and GPU checks, and installation. The CMake release host links the generated Blood library directly. Mac hot reload uses the existing development launcher.

### Mac launchers

Run `./bootstrap.sh` from the repository root on an Apple silicon Mac with macOS 15 or later and the Apple command line tools installed. Each launcher builds a locally signed app on first use and includes its Qt runtime.

| Launcher | What to try | Source |
| --- | --- | --- |
| [Run.command](Run.command) | **Cabin climate** simulates two temperature zones. Drag the dials, hold the step buttons, link the zones with Sync or choose a fan level. | [Cabin](cabin/app.blood) |
| [Gallery.command](Gallery.command) | **Signal studio** uses a slide and fade entrance for the header waveform. Change waveform, drag the sliders and watch the preview, period and RMS level update. | [Gallery](examples/gallery/app.blood) |
| [Preferences.command](Preferences.command) | **Sound preferences** has twelve local audio profiles with independent volume and enablement. | [Preferences](examples/preferences/app.blood) |

Cabin has no vehicle connection. Preferences keeps its changes in memory and leaves system audio alone.

The launchers verify the app signatures. When a synced folder adds Finder metadata, the launcher uses a verified local copy. See the [Cabin preview](docs/cabin-motion.mp4), [Cabin Metal capture](docs/benchmark/cabin.png) and [Signal studio screenshot](docs/gallery.png). The preview is a fixed-step recording of native Qt frames. Its 60 Hz timeline is independent of the performance measurements.

## Keyboard and pointer input

Click or tap a control to focus it. A pointer press hides the keyboard indicator. The next navigation or activation key reveals it, including an arrow at a slider limit. Moving over another control leaves keyboard focus alone. Compare Signal Studio [immediately after clicking 100%](docs/focus/click.png) and [after pressing Left](docs/focus/left.png). Frequency stays at 3 Hz.

| Input | Effect |
| --- | --- |
| Tab or Shift-Tab | Move forward or backward in the current layout, skipping disabled controls and wrapping at either end. |
| Space, Return or keypad Enter | Activate a focused button, segment, checkbox or switch once. |
| Left or Down, Right or Up | Step a dial or slider by one unit, or select a neighbor in a segment or step group. |
| Home or End | Move to a range endpoint or select the first or last option in the focused group. |
| Page Up or Page Down | Move through a scrollable list or a paged pane. With multiple panes, focus a control inside one first. |
| Wheel or trackpad over a list | Scroll continuously. Pixel deltas take precedence. Drag the thumb or pan from a row for direct movement. |
| Find (⌘F on Mac) | Focus the visible search field and select its text. Escape cancels composition first, then clears the query. |
| Right-click, Menu or Shift+F10 | Show a control’s secondary action. Choose it with Return, Space or a click. Escape dismisses it. |
| Wheel over a paged pane | Page in the direction delivered by Qt. The host accumulates partial steps. |
| Escape during a press | Cancel capture and stop repeating. Moving a button release outside its target also cancels the tap. |

### Try Preferences with the keyboard

Start with a fresh [Preferences](examples/preferences/app.blood) window at its default size. For an offscreen run, use `./build.sh preferences --test`. The interactive command `./build.sh preferences --dev` opens a window.

1. Press ⌘F and type **Studio**. Tab twice, past Clear, then press Return. Studio starts at 50%.
2. Tab twice, past Enabled, then press Right. Volume becomes 51%. Shift+F10 opens **Restore defaults**. Press Escape to keep the change.
3. Press Shift+Tab and Space to disable Studio. Volume stays at 51%. Tab now skips the disabled slider.
4. Press Tab and Return to reset Studio to enabled at 50%. Tab returns to search. Tab again and press Space to clear the filter.

![Studio at 51% with the keyboard focus on Output volume](docs/desktop/studio.png)

### Add a scrolling list, search and a secondary action

Set `logical: true` in `bqt.Window` to keep sizes in logical pixels. [Preferences](examples/preferences/app.blood) uses `bqt.adaptive<Action>(move compact, move wide, 940.0)`. Only the selected branch contributes controls. The compact layout switches between the profile list and editor with a Back action.

```blood
let row = bqt.control<Action>(bqt.action<Action>(move content, .Select {id}),
                              100+id, spec.name.clone(), true)
rows.push(bqt.context<Action>(bqt.selected<Action>(move row, id == s.selected),
                              "Restore defaults", .Restore {id}))
let list = bqt.scroll<Action>(move rows, 4, 60.0, gap: 6.0)
let field = bqt.search<Action>(s.query.clone(), "Search profiles", .Search, .{})
```

- The positive key `4` owns the viewport offset. Reserve it for the scrollbar and use separate stable IDs on the rows. The list uses a uniform row height. Offscreen rows stay available to Tab and assistive actions. Only intersecting rows contribute draw commands. Keep lists modest because the layout still visits every row.
- Put a single search field above the list. Implement `update_text(mut s: State, action: Action, text: str)` in [text.blood](examples/preferences/text.blood) in your app directory. Store the committed string in the model and return it to `search` on each view update. The adapter accepts up to 4,096 UTF-8 bytes. Qt handles composition, selection and editing with UTF-16 offsets. The sample uses case-insensitive substring matching on its English preset names.
- Bind the row ID into the secondary action so restoring an unselected row leaves the active profile intact. The preview supports one command per context menu. Keep a visible equivalent for touch.

### Support screen readers

Supply each control with a stable ID and a descriptive name. Use `bqt.selected` for the current row. For scaled integer values, set `Range.unit_step` to the physical value of one model tick. Cabin uses `0.5` for its half-degree temperature controls. The [Qt bridge](host/accessibility.hpp) exposes a window, a pane and its live controls. It reports clipped global bounds, disabled and checked states, focus, selection and numeric ranges. A menu temporarily owns navigation. An offscreen row can be focused to reveal it. Editing and accessibility actions use the same model updates as pointer and keyboard input. See the [verification report](docs/phase10.md) for the automated checks and the remaining native tests.

### Give a control an identity

Static layouts can keep their existing declarations. In a changing list, give each interactive widget a stable positive integer derived from the model. Keep it unique within the window. Zero uses the traversal position. The ID space is independent of transition and retention keys.

```blood
let volume = bqt.slider<Action>(.{value: p.volume, high: 100}, .Volume, GOLD, basis: 56.0)
bqt.control<Action>(move volume, 201 + 3*s.selected, "${spec.name} volume", p.enabled)
```

- Wrap a single interactive widget with [`control`](framework/identity.blood). Use a meaningful name, especially for sliders and icon-only actions. A dial or stepped selector takes one ID. The role and part distinguish the individual targets within it. Segment options use their option index. Give independently reorderable rows their own IDs.
- Use `bqt.action<Action>(move content, .Select {id})` for a composite button made from static labels or artwork. Wrap the result with `control`. Use `bqt.pages<Action>(move pane, .Previous, .Next)` for discrete paging. Handle each action in the model and clamp at the ends. A page contains only the currently visible rows.
- A press follows the ID across layout changes. Releasing over a replacement never activates it. Removal, disablement or an ID collision retires the old capture. All controls sharing a duplicate ID are disabled and the development host logs the conflict. Lost mouse grabs, focus loss and deactivation cancel repeats.
- [`control_info(ui, index)`](framework/identity.blood) returns a copy of a target’s ID, role, part, name, enabled state, focus, ring visibility, capture and bounds in registration order, including disabled entries and the scrollbar. Tab skips those entries.
- [Input kinds](framework/input.blood) 1–11 and `Event<Action>` are unchanged. Kinds 12–13 page by keyboard, 14–15 page under the pointer, 16 probes a pane without changing state and 17–18 jump to range endpoints. The [shared export list](host/exports.def) adds `ui_desktop` for wheel and context commands, `ui_text` for committed edits, `ui_describe` for a bounded control snapshot and `ui_action` for assistive input. `ui_work` indices 6 and 7 report a held repeat and the first duplicate ID.

## Edit a running app

From the project directory, run the following commands in Terminal. The first command is needed only to prepare or restore the project cache. It requires the Apple command line tools and downloads about 283 MiB of hash-checked archives for Blood 0.0.28 and Qt 6.10.2.

```sh
./bootstrap.sh
./build.sh cabin --dev
```

1. Wait for `BQT_RELOAD ready` and change the fan speed.
2. Open [cabin/app.blood](cabin/app.blood), edit the text `Fan speed` and save. The label changes in the same window and the fan keeps its setting.
3. Edit a color or a layout value. A failed compilation leaves the current window running. Correct the source and save again. Close the window to end the session.

Use `./build.sh gallery --dev` for Signal studio or `./build.sh counter --dev` for the minimal example. The developer host checks the app and framework directories plus the Blood adapters every 150 ms, groups saves for 180 ms and compiles on a separate process. It discards superseded builds. The C++ host needs a restart after native changes.

Each candidate must match the original generated C header, accept the live model and produce a valid first display list. The new model must pass `valid` and round-trip to the same JSON bytes within 1 MiB. Restart for incompatible model changes or to pick up new initial values. Focus and in-progress gestures reset on a successful swap. The host loads trusted local code in process. An error in a later event handler can still terminate the session. The release apps link Blood statically and exclude the watcher and module loader.

## Write a screen

Copy [examples/counter](examples/counter) into a new folder under `examples/`. Match the folder, package name and namespace. Run `./build.sh yourname --dev`.

- Give `State` defaults and derive `std.Json`. Small value models can also derive `Copy`. Define a copyable `Action` enum. Check model invariants in `valid(s: State) -> bool` for hot reload.
- Return the title, design size and minimum size from `window()`. Compose a `bqt.Node<Action>` tree in `view(s)`. Handle `bqt.Event<Action>` values in `update(mut s, e)`.
- Use `row`, `column` and `space` for layout. Positive `basis` reserves scaled design units. Flexible children share remaining space by `weight`. Use `gap`, `inset_x`, `inset_y`, `radius` and ARGB `background` for panels.
- [view.blood](framework/view.blood) contains the complete declarations. Existing controls include text, icons, toggles, buttons, steps and dials. [controls.blood](framework/controls.blood) implements the additional controls.

| Component | Values and interaction |
| --- | --- |
| `slider` | Tap or drag to an absolute integer in a range. Arrow keys step by one. |
| `segments` | Select an option by zero-based index. |
| `checkbox` | Send 1 for checked and 0 for unchecked. |
| `progress` | Display a range as a bar with clamped fill. |
| `badge` | Show a short label with an accent color. |
| `sparkline` | Plot equally spaced samples, clamped to −1 through 1, with an optional grid. |

## Incremental state and layout

[Cabin](cabin/app.blood) has four independently retained regions. Sync drives the header, the half-degree temperatures drive the two dials, and the fan level drives the footer. Input handlers change only affected fields. Linking different temperatures updates the passenger immediately. While linked, one temperature edit updates both dials. Dragging within a step and pressing an arrow at a limit avoid redundant value changes.

```blood
bqt.retain<Action>(move footer, 4, s.fan)
```

- Give each retained region a stable, unique positive key. Retention keys and motion keys have separate namespaces. The outermost retained region owns any nested ones.
- Change the integer revision whenever a dependency changes, including text, style, actions and animation targets. A single value like `s.fan` can serve as its own revision. For multiple dependencies, use a version counter or keep the subtree unretained. A stale revision can leave old content or input actions on screen.
- [The cache](framework/retain.blood) checks the assigned box, scale, input order, local focus, press and hover, motion settings and active transitions. A hit reuses drawing records, text, hit targets and settled tracks. Changed order or duplicate keys prevent reuse. Active animations still advance. Resize and hot reload refresh affected content.
- [The adapter](host/entry.blood) builds the view at startup and after a model action or restore. Keep `view` a function of state. During animation, focus, hover and resize it borrows the existing tree. The host keeps the last complete display list. On eligible animation ticks, Blood supplies just the records that changed.
- Set `BQT_FULL_LAYOUT=1` to rebuild the view and layout on every update. `BQT_TRACE=1` prints view builds, node visits, reused and rebuilt scopes and replayed command counts.

### Press and release

The [Qt host](host/main.cpp) routes a press to Blood immediately. For a resting button whose press changes only its appearance, the host asks Qt to paint it at the next polish pass, before scene synchronization. If release arrives first, the release supplies that frame, including the new model and labels. A held button still shows its pressed state in the next frame. Auto-repeat starts at the original press.

A direct drag, slider change, pending model update or running animation keeps synchronous rendering. A resize, cancellation or successful reload clears superseded press feedback. The [interaction tests](tests/checks.hpp) cover same-frame taps, feedback before release, cancellation and direct input.

### What happens on an animation tick

- A tap updates the model and labels immediately. If only a [stepped selector](framework/step_patch.blood) is moving, Blood samples the original easing curve and returns up to 128 pairs of record indices and colors. The animation still reaches its deadline even when rounding yields no color change.
- A single moving [dial](framework/dial_patch.blood) can update the sweep, the three pointer circles and the marks that changed color. Blood supplies at most 149 records. The host applies the records to its previous frame.
- A single [toggle](framework/toggle_patch.blood) updates at most three records for its rail, knob and label. The text and hit targets stay in place. All three motion paths skip tree traversal and preserve the current track for interruption or reversal. A Sync action that moves a second control uses normal layout.
- The [Qt host](host/main.cpp) validates the indices before updating the display list and the appropriate [layer](host/layers.hpp). A resize, input, mode change, competing animation, duplicate key, missing dial geometry or change in record count takes the normal rendering path. This includes linked temperature changes that move both dials. The renderer also checks that a moving pointer stays inside its cached layer.
- Phases 10 and 11 use development interface version 9. Restart the host when upgrading. Older modules lack the desktop and accessibility exports. Tracing, full redraw and full layout disable motion patches.

## Declare motion in Blood

[Cabin](cabin/app.blood) declares a transition beside each control. Give every animated control a distinct, stable positive key within its window. The driver's dial uses key 1, the passenger dial uses 2, Sync uses 3 and the fan uses 4.

```blood
bqt.toggle<Action>("Sync", s.synced, .Sync, ICE, basis: 142.0,
                   transition: .{key: 3, duration_ms: 180, easing: .EaseInOut})
```

Dials, toggles, stepped selectors, sliders and progress bars accept a transition in their layout. Choose `.Linear`, cubic `.EaseOut` or smoothstep `.EaseInOut`. Omitting the key or using a nonpositive duration applies changes immediately. Dials and sliders track a direct drag without smoothing. The model and numeric labels always reflect the current target. Retargeting begins at the interpolated value, including when two inputs arrive between frames.

[Signal studio](examples/gallery/app.blood) uses a separate entrance animation for a subtree.

```blood
bqt.enter<Action>(move mark, key: 4, duration_ms: 160, from_y: 10.0)
```

The subtree moves from the specified offset in design units and fades in on mount. Set `from_x` for horizontal motion or `fade: false` for translation alone. Siblings keep their layout slots. Hit targets follow the translation and remain disabled at zero opacity. Fading scales each primitive's alpha, so overlapping translucent shapes can blend individually. Removing the key for a frame allows the entrance to replay.

The [Blood timeline](framework/motion.blood) lives with the active input state. The [Qt clock](host/clock.hpp) requests updates only while a track is active. The host reads the macOS Reduce Motion preference on startup. Set `BQT_REDUCED_MOTION=1` to disable motion or `BQT_REDUCED_MOTION=0` to enable it. A live reload restores the model and creates a fresh timeline.

## Native rendering

[Blood layout](framework/layout.blood) runs on the CPU. [The scene graph](host/gpu.hpp) retains geometry and text nodes. The renderer keeps three slots for recent glyph runs per label. It omits a clip only when the positioned glyphs fit inside the box with a margin. When only the color changes on a label of up to 32 UTF-8 bytes, the renderer keeps up to 24 additional tinted text nodes for that label. Only the selected color is attached. A repeated color reuses its glyphs and clip. When the text or layout changes the extra variants are discarded. The cache belongs to the scene graph.

- A [capsule and adjacent circular thumb](host/direct.hpp) can share one mesh. Blood keeps the two original records. The renderer draws the rail first, omits coincident endpoints and keeps the label separate. Standalone horizontal capsules such as fan steps use the same indexed outline. A cached layer whose positions and text ranges stay fixed can reuse its bounds and local coordinates when only colors or label bytes change.
- An opaque rounded fill can change color in its existing vertex buffer. Its transparent antialiasing fringe and indices stay in place. The renderer also reuses identical index buffers when a pointer moves, omits zero-area triangles on fine line caps and reserves extra space when a sweep grows. Large, pixel-aligned opaque rectangles use a flat material. Thin separators can still batch with neighboring meshes.
- [Dial marks](framework/ticks.blood) keep their stroke endpoints across frames. Crossing a tick changes its color. Each window retains at most four sets of marks. A new size, position, tick count or accent selects a matching set or constructs a fresh one.
- [Direct mesh generation](host/direct.hpp) emits shared vertices and indices for arcs and ellipses in a single pass. [Other shapes](host/mesh.hpp) still use [vertex packing](host/indexed.hpp) when it saves space. The renderer keeps the original triangle ordering, antialiasing and round caps.
- On Metal, [the planner](host/layer_plan.hpp) reserves up to eight [Qt Quick layer](https://doc.qt.io/qt-6/qml-qtquick-item.html#layer.enabled-prop) textures. [Blood](host/entry.blood) identifies dense retained regions with at least 64 records. These have first priority. Small groups of cubic contours and round keys can use the remaining slots. Each small texture must fit within 256 × 256 physical pixels, including padding. Other commands draw directly in their original order.
- [The host](host/layers.hpp) draws a dense layer directly when a moving arc would otherwise require a new texture every tick. It keeps the same local coordinates, glyph rendering and nodes. A later full submission that reuses the interval restores its texture. A layout change or forced rebuild resets this choice. This can change channel rounding slightly. Set `BQT_NO_LAYERS=1` to disable the layer planner.
- The host uses the Metal render pass clear for a square-cornered, opaque background that fills the window. It skips the redundant full-screen rectangle in the scene graph while keeping the Blood display list intact. Translucent, inset or rounded backgrounds keep their normal geometry.
- Unchanged command intervals skip scene reconciliation. The host computes drawing bounds for tile damage and cached layer placement. Native mesh comparisons use just the command spans and their text data.

Software rendering automatically uses the [tile renderer](host/tiles.hpp). `BQT_RENDERER=tiles` selects it explicitly. `BQT_FULL_REDRAW=1` rebuilds the render nodes independently of layout reuse. `BQT_TRACE=1 ./build.sh cabin --dev` includes changed nodes, generated mesh bytes or tile counts and image bytes. The reported renderer time excludes layout and GPU execution.

Use simple filled contours for custom cubic artwork. Self-intersecting paths and compound fills with holes are outside this mesh renderer's scope. Per-control screen-reader support, physical touchscreen tests and embedded GPU benchmarks remain open.

## Benchmark

See the [Phase 7 and 8 results](docs/benchmark/pooled.md), [24-pair session](docs/benchmark/results.md), [48-pair session](docs/benchmark-repeat/results.md) and [method](bench/README.md). Animations are enabled for both builds. The default comparison runs 24 alternating pairs, with 13,056 timed frames per phase. The report separates tap CPU time from later ticks and lists GPU p99, maximum and the number of runs that improved for each control.

```sh
./bench/run.sh --build
./bench/run.sh --check
./bench/run.sh --measure
```

The software check and the Metal benchmark each use a single offscreen Qt Quick window. Neither creates a desktop window or sends system input. The check leaves saved measurements intact. The measurement command replaces the results under `build/benchmark/` after validation. Use `./bench/run.sh` to build and measure in one step.

## Build and verify

```sh
./build.sh cabin
./build.sh gallery
./build.sh preferences
./Run.command --check
./Gallery.command --check
./Preferences.command --check
./build.sh cabin --test
./build.sh gallery --test
./build.sh counter --test
./build.sh preferences --test
./build.sh gallery --gpu-test
./build.sh preferences --gpu-test
./bench/run.sh --verify-current
./bench/run.sh --verify-current-metal
./tests/hot.sh
```

- The Mac build script checks and lints Blood and runs the native tests. The Cabin model suite covers 438,480 transitions and boundary cases. Release builds create ad hoc signed macOS bundles in `build/`.
- `--test` uses offscreen software rendering. `--gpu-test` runs the same interaction suite on an [offscreen Metal texture](tests/metal.hpp). It requires GPU access and rejects a visible window or platform handle. [Qt tests](tests/checks.hpp) cover touch, keyboard, held buttons, window sizes and exact comparisons of incremental and full renders on the same backend. [Parity tests](tests/retained.hpp) run 1,500 randomized frames through independent retained and full-layout Cabin instances. Motion patch tests check full-frame parity, simultaneous controls, reversal, zero-sweep transitions, toggle colors and undersized buffers. Cabin also exercises real-time animation, interruption, clock suspension and reduced motion. [Direct mesh tests](tests/direct_checks.hpp) and [packing tests](tests/mesh_checks.hpp) compare expanded triangle streams byte for byte and check buffer reuse. The switch tests expand both parts at 1×, 1.5×, 2× and 3×, checking that only triangles with coincident vertices disappear. [Raster tests](tests/tiles.hpp) compare against a fresh image at 1×, 1.5× and 2×.
- The interactive launchers and `--dev` open desktop windows. Both test modes, `--check` and the benchmark audits use the offscreen Qt platform. Use `BQT_FOCUS_DIR=build/focus ./build.sh gallery --test` to capture the click and keyboard frames. The two `--verify-current` modes compare the current Cabin implementation to the archived Phase 8 build without replacing the timing reports.
- [hot.sh](tests/hot.sh) edits disposable copies of all four apps. It checks recovery from syntax errors, incompatible state, a changed native record layout and an old module version. It also checks the duplicate ID warning.
- Set `BQT_CACHE` to choose another build cache, or supply `blood` on PATH and set `QT_ROOT` to a compatible Qt SDK. See [notices](notices) for runtime licenses and upstream sources.

## 1.0-beta showcase requirement

The announcement requires 20 interactive demonstrations, including Cabin climate and Signal Studio. The [showcase workspace](showcase/README.md) tracks the app list and [rehearsal steps](showcase/BETA.md). At 1.0-beta, rebuild it against the beta framework and host, run all 20 workflows and verify the deliverable on the target machine. The separate showcase preview is based on Phase 7.
