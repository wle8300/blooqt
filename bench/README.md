# Cabin climate benchmark · Phase 7

[Results](../docs/benchmark/results.md) · [Frame data](../docs/benchmark/raw.csv) · [Environment and audit](../docs/benchmark/system.txt) · [Offscreen Metal capture](../docs/benchmark/cabin.png)

## Results on this Mac

On this Apple M1, the offscreen Metal runner compared 24 alternating pairs with 16 gestures per control, 384 taps per control in each build. Both versions animated all 13,056 frames. The audit found no pixel differences across 80 matched frames. All 13,056 measured frame pairs supplied GPU timestamps.

| Measure | Phase 6 | Phase 7 | Change |
| --- | ---: | ---: | ---: |
| Fan tap CPU median | 142.6 µs | 130.8 µs | −8.3% |
| Dial tap CPU median | 169.2 µs | 142.0 µs | −16.1% |
| Sync CPU median, all ticks | 133.5 µs | 36.3 µs | −72.8% |
| Sync GPU p99 | 1.890 ms | 1.746 ms | −7.6% |
| Sync GPU maximum | 20.838 ms | 3.084 ms | −85.2% |
| Dial GPU p99 | 3.027 ms | 2.837 ms | −6.3% |
| Fan GPU p99 | 1.627 ms | 2.090 ms | +28.5% |
| Overall GPU p99 | 2.250 ms | 2.263 ms | +0.6% |

Both tap CPU medians and p95 values improved. Fan tap CPU p99 rose from 1.84 ms to 4.48 ms. Later fan ticks took 6.9% longer at the median. The longest measured CPU interval across the three controls reached 129.0 ms on a dial frame. These are elapsed times around input and synchronization, including any scheduling delays.

**The GPU result varies across runs.** Sync frames over 2 ms fell from 41 to 29. The maximum in Phase 6 included one unusually slow 20.84 ms frame. Sync p99 improved in 8 of 24 individual pairs, while the median of those run p99 values increased 17.8%. This limits confidence in a repeatable improvement. Pooled GPU p95 increased 14.1% and the overall maximum rose from 38.32 to 38.80 ms. Median GPU time per complete gesture increased for all three controls. The next measurements should focus on fan frames and repeatability under controlled system load.

## What changed

- The [Cabin screen](../cabin/app.blood) is unchanged. When an idle button has only a visual press state, [the host](../host/main.cpp) waits until the next Qt polish pass to draw the press. A same-frame release renders the final state immediately. The driver checks that no tap remains pending before polish. A press that updates the model, including a direct drag, renders synchronously.
- When only [Sync](../framework/toggle_patch.blood) animates, Blood updates the existing rail, knob and label records without walking the layout tree. The [scene graph](../host/gpu.hpp) reuses previously drawn text colors for short labels. The [log](../docs/benchmark/system.txt) counts cache hits separately from label changes. A hit still updates the scene and renders the frame.
- The final renderer combines a [switch rail and thumb](../host/direct.hpp) into one indexed mesh, removes zero-area joins and preserves their draw order. It also reuses the bounds of dense dial layers when only label bytes and colors change. The Blood records remain separate for validation and software rendering.
- Both phases execute the same release-mode inputs. The runner verifies zero layout visits and four reused regions for animation ticks on isolated fan and dial controls in both versions, and for isolated Sync ticks in Phase 7. The tap itself still composes a view. When Sync also changes the passenger setting, both phases use normal layout.

## Development comparison

An earlier build used the same tap scheduling, toggle updates and text cache with separate rail and thumb meshes. In its own 24-pair run, fan and dial tap CPU medians fell 8.8% and 8.5% relative to Phase 6. Sync GPU p99 improved 1.4% while its maximum rose from 3.07 to 4.22 ms. That prompted the mesh and layer changes. All tables in the linked report use only the final build and its own freshly measured Phase 6 baseline.

## One window, no desktop interaction

- [The session](session.mm) owns one Qt application and one [QQuickWindow with QQuickRenderControl](https://doc.qt.io/qt-6/qquickrendercontrol.html). It requires the offscreen Qt platform. It never presents the window, requests macOS activation or moves the system pointer. A guard rejects a visible window or a native window handle.
- Both versions draw to the same [Metal texture](https://doc.qt.io/qt-6/qquickrendertarget.html#fromMetalTexture) using a shared device and command queue. The Qt RHI backend is explicitly enabled. The timing run fails if the selected renderer is software, the wrong native path executes or a timing sample is missing.
- The [Phase 6 snapshot](phase6-source.tar.gz) omits local archive metadata and preserves the original host, Blood framework, Cabin, build script and environment from the previous ZIP with SHA-256 `fb591a9c358587a0ff56ffc051b1b6f943b300d080d827979386d651bc531e2a`. The [runner](run.sh) builds two release libraries with matching flags. Each module exports only the common trial function. Each trial starts with a new model, canvas, motion timeline and renderer nodes. The window, device, Qt caches and render target persist across trials.
- The runner measures Phase 6 again in the same session as Phase 7. Earlier measurements can differ with system load. Platform fonts may differ from the native launcher.

## Matched inputs

[The driver](cabin.mm) delivers mouse press and release directly to Qt, then advances the Blood clock at 60 Hz until the first settled frame. These are logical timestamps. The benchmark runs without waiting for display refresh. It checks animation state, distinct start, middle and end frames, scene synchronization and view reuse. The phases must produce identical SHA-256 hashes of the drawing records and UTF-8 labels for every timed frame pair.

| Sequence | Alternating action | Frames per gesture | Timed frames per phase |
| --- | --- | ---: | ---: |
| Fan | Level 4 and level 3 | 10 | 3,840 |
| Dial | Driver plus and minus, 20.5 °C ↔ 21.0 °C | 12 | 4,608 |
| Sync | Link and unlink with equal temperatures | 12 | 4,608 |

The session starts with an untimed audit of 80 frames per phase. The 68 frames of the three standard gesture pairs are joined by the first 12-frame Sync transition with unequal temperatures. It compares all BGRA channels on a 1000 × 620 target and rejects differences over two levels out of 255. The audit records the actual maximum. Each of 24 timed pairs runs four warm-up gestures per workload before 16 timed gestures. Pairs alternate which phase goes first. That gives 384 gestures per workload per phase and 26,112 timed frames total. The initial Sync action with unequal temperatures is part of warm-up and excluded from the timing tables.

## How to read the measurements

- **Input** includes Qt event dispatch or the animation tick, the state update, layout and host submission. Tick zero covers both press and release in one frame. This measures a quick tap. A hold spanning multiple frames has a separate pressed state.
- **Qt sync** uses the interval between Qt's `beforeSynchronizing` and `afterSynchronizing` signals. **Combined CPU** sums that and input within each frame. This elapsed time covers part of the host work and can include scheduling delays.
- **GPU** uses the timestamps on Qt's actual Metal command buffer. **Wall** runs from input until the synchronous texture read completes. The CPU readback follows GPU completion. The columns overlap.
- p95 and p99 use nearest ranks, and the maximum is the single slowest observation. The CSV includes every timed sample. The comparison keeps the previous total frame count and doubles the gestures per run. Each control now supplies 160 or 192 frames per run, so its p99 is its second-slowest frame. With eight gestures per run the p99 and maximum were identical. Each pooled run covers 544 frames. The median of run maxima is the midpoint of the 12th and 13th sorted peaks. The paired table counts only strictly lower values, so ties never count as wins. Other work on the Mac, GPU clock changes and scheduling can affect the upper tail. The results do not establish live FPS, whole-process CPU use, touch latency or performance on vehicle hardware.
- **Work counters** measure the renderer's explicit writes to Qt geometry and the Blood layout work. Mesh bytes include changed vertex and index data. Metal driver transfers and Qt-internal batching are outside that count. The tap is included when averaging layout visits. A tick that updates only existing records reuses the layout of all four regions.

## Reproduction

After [bootstrap](../GUIDE.md), run these commands in the project root.

```sh
./bench/run.sh --build
./bench/run.sh --check
./bench/run.sh --measure
```

The software check runs the audit alone and leaves the saved benchmark intact. `./bench/run.sh` builds and measures in one step. Measurements replace files in `build/benchmark/` only after verification. `BQT_RUNS` and `BQT_GESTURES` accept even counts from 2 to 1000. To regenerate the report without launching Qt, use `./bench/report.sh build/benchmark/raw.csv`. Set `BQT_CAPTURE_DIR` to an empty directory for an optional preview sequence after the last measurement.
