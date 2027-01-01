# Cabin climate benchmark · Phase 8

[Combined report](../docs/benchmark/pooled.md) · [First session](../docs/benchmark/results.md) · [Follow-up](../docs/benchmark-repeat/results.md) · [Metal capture](../docs/benchmark/cabin.png)

## What improved on the M1

Across both sessions, GPU p99 fell **8.3%**. The fan used less GPU time at the median and p95, and its slowest frame fell below 1 ms. **The pooled fan p99 still rose 2.0%.** Each build contributed 39,168 timed frames with animations enabled.

| GPU measure | Phase 7 | Phase 8 | Change |
| --- | ---: | ---: | ---: |
| Fan median | 99.0 µs | 90.5 µs | −8.6% |
| Fan p95 | 116.6 µs | 102.0 µs | −12.6% |
| Fan p99 | 523.8 µs | 534.2 µs | +2.0% |
| Fan maximum | 1.487 ms | 0.931 ms | −37.4% |
| Median per complete fan gesture | 997.3 µs | 913.0 µs | −8.5% |
| Overall p95 | 143.0 µs | 122.5 µs | −14.3% |
| Overall p99 | 603.5 µs | 553.6 µs | −8.3% |
| Overall maximum | 21.977 ms | 1.481 ms | −93.3% |
| Frames over 1 ms | 36 | 4 | 32 fewer |

### How repeatable was the result?

- **Fan.** Phase 8 had a lower fan p99 in 53 of 72 paired runs. The median of the run p99 values fell 13.3%. Pooling individual frames gives a different result because slow frames sometimes arrived in clusters. In the [first 24 pairs](../docs/benchmark/raw.csv), fan p99 went from 139.1 to 313.1 µs. In the [next 48 pairs](../docs/benchmark-repeat/raw.csv), it went from 670.0 to 634.3 µs. Both sessions used the same builds. All samples from both sessions are included.
- **Fan spikes.** Of 11,520 fan frames per build, 124 in Phase 7 and 125 in Phase 8 took over 500 µs. The spikes appeared at every tick, including 12 and 14 respectively on the final tick with no changed nodes. The number above 1 ms fell from five to zero. The median of the fan maxima per run rose from 278.2 to 480.4 µs. These measurements do not establish a consistent improvement at the extreme tail.
- **Overall.** GPU p99 improved in both sessions and in 56 of 72 pairs. One Phase 7 dial frame accounted for the 21.977 ms maximum. The follow-up maxima were much closer at 1.487 and 1.481 ms. The median of all run maxima changed by only −0.1%. The single largest reduction is a poor predictor of future spikes.
- **CPU.** Combined median CPU time per fan frame fell 17.4% and per dial frame fell 11.4%. Fan tap p95 increased 7.9%. Dial and Sync tap medians rose 5.7% and 2.4%.
- **Visual checks.** Every timed pair matched its Blood drawing records and labels. In each 92-frame pixel audit, 1,698,803 of 57,040,000 pixel comparisons differed, with the largest channel difference at the existing tolerance of 2/255. Rendering to a texture and rendering directly can round colors differently. Both [first](../docs/benchmark/system.txt) and [follow-up](../docs/benchmark-repeat/system.txt) logs include the hardware, audit and matched frame counts.

## What changed

- The [Cabin app](../cabin/app.blood), Blood code, screen size, animation curves and gesture sequence are identical. The changes are in the Qt renderer.
- [Fan step geometry](../host/direct.hpp) shares the indexed capsule outline with switch rails. Each recolored step writes 540 bytes of vertices, down from 588. The [mesh tests](../tests/direct_checks.hpp) compare the triangles and reject dropped triangles unless vertices coincide.
- [The layer planner](../host/layer_plan.hpp) uses four spare textures for the two icons and the two round fan keys. Each fits within 256 × 256 physical pixels. The two dense dial regions have priority. The canvas can allocate at most eight textures through this planner.
- [The renderer](../host/layers.hpp) draws a moving dial directly in the main pass once it receives an arc patch. This removes an intermediate pass on subsequent ticks. It keeps the same nodes and local coordinates. An unchanged submission makes the interval eligible for caching again. The next gesture can change the label and ink without cycling the layer off and on at each tap.
- The driver verifies that isolated animation ticks in both builds reuse all four regions with zero layout visits. Each tap still composes its view. Both builds use normal layout while the first Sync transition also moves the passenger dial.

## One window, no desktop interaction

- [The session](session.mm) owns one Qt application and one [QQuickWindow with QQuickRenderControl](https://doc.qt.io/qt-6/qquickrendercontrol.html). It requires the offscreen Qt platform. It never presents the window, requests macOS activation or moves the system pointer. A guard rejects a visible window or a native window handle.
- Both versions draw to the same [Metal texture](https://doc.qt.io/qt-6/qquickrendertarget.html#fromMetalTexture) using a shared device and command queue. The Qt RHI backend is explicitly enabled. The timing run fails if the selected renderer is software, the wrong native path executes or a timing sample is missing.
- The [Phase 7 snapshot](phase7-source.tar.gz) comes from [760cd19](https://github.com/wle8300/blooqt/tree/760cd19e1131f59bc263d4fe3ed719a2bd80ae50) and the [Phase 8 snapshot](phase8-source.tar.gz) from [86599e2](https://github.com/wle8300/blooqt/tree/86599e2e3335ee452c4f76ba9d039d8433857106). Each contains that commit’s host, framework, Cabin, build script and environment. The [runner](run.sh) checks both SHA-256 digests before extracting the corresponding sources and builds both release libraries with matching flags. Each module exports only the common trial function. Each trial starts with a new model, canvas, motion timeline and renderer nodes. The window, device, Qt caches and render target persist across trials.
- The runner measures Phase 7 again in the same session as Phase 8. Earlier measurements can differ with system load. Platform fonts may differ from the native launcher.

## Matched inputs

[The driver](cabin.mm) delivers mouse press and release directly to Qt, then advances the Blood clock at 60 Hz until the first settled frame. These are logical timestamps. The benchmark runs without waiting for display refresh. It checks animation state, distinct start, middle and end frames, scene synchronization and view reuse. The phases must produce identical SHA-256 hashes of the drawing records and UTF-8 labels for every timed frame pair.

| Sequence | Alternating action | Frames per gesture | Timed frames per phase, both sessions |
| --- | --- | ---: | ---: |
| Fan | Level 4 and level 3 | 10 | 11,520 |
| Dial | Driver plus and minus, 20.5 °C ↔ 21.0 °C | 12 | 13,824 |
| Sync | Link and unlink with equal temperatures | 12 | 13,824 |

Before timing, both builds render 92 audit frames. These cover 68 standard gesture frames, the 12-frame first Sync transition with unequal temperatures, and [12 extra frames](trial.hpp) for dial reversal, a fan interruption and repeated settled views. The check compares all BGRA channels on the 1000 × 620 target and rejects a difference over two levels out of 255. The Metal audit checks that only the moving dial stops using a texture and that both textures return when the view stabilizes.

Each paired run starts with four warm-up gestures per workload before 16 timed gestures. Pairs alternate which phase goes first. The first session had 24 pairs and the follow-up had 48 pairs. Together they cover 1,152 gestures per workload per phase and 78,336 timed frames in total. The initial Sync action with unequal temperatures is part of warm-up and excluded from the timing tables.

## How to read the measurements

- **Input** includes Qt event dispatch or the animation tick, the state update, layout and host submission. Tick zero covers both press and release in one frame. This measures a quick tap. A hold spanning multiple frames has a separate pressed state.
- **Qt sync** uses the interval between Qt's `beforeSynchronizing` and `afterSynchronizing` signals. **Combined CPU** sums that and input within each frame. This elapsed time covers part of the host work and can include scheduling delays.
- **GPU** uses the timestamps on Qt's actual Metal command buffer. **Wall** runs from input until the synchronous texture read completes. The CPU readback follows GPU completion. The columns overlap.
- p95 and p99 use nearest ranks, and the maximum is the single slowest observation. The CSV includes every timed sample. Each control supplies 160 or 192 frames per run, so its p99 is its second-slowest frame. Each pooled run covers 544 frames. The median of run maxima is the midpoint of the two central sorted peaks. The paired tables count strictly lower values. Spike counts use strict thresholds of 1 ms, 2 ms and 1/60 of a second. A GPU sample below 1/60 of a second alone cannot establish a 60 Hz frame rate. Other work on the Mac, GPU clock changes and scheduling can affect the upper tail. The results do not establish live FPS, whole-process CPU use, touch latency or performance on vehicle hardware.
- **Work counters** measure the renderer's explicit writes to Qt geometry and the Blood layout work. Mesh bytes include changed vertex and index data. Metal driver transfers and Qt-internal batching are outside that count. The tap is included when averaging layout visits. A tick that updates only existing records reuses the layout of all four regions.

## Reproduction

After [bootstrap](../GUIDE.md), run these commands in the project root. The historical benchmark always uses the two pinned snapshots. Run `--build` once after upgrading from the original Phase 8 runner to populate its separate cache.

```sh
./bench/run.sh --build
./bench/run.sh --check
./bench/run.sh --measure
```

The default run covers 24 pairs. Save the output before repeating with `BQT_RUNS=48 ./bench/run.sh --measure`. Each invocation uses one offscreen window. To recompute the combined report from the two checked-in captures, run [`./bench/pooled.sh`](pooled.sh). It validates the two CSV files separately and offsets only the second session’s run numbers before computing percentiles from individual frames.

The software check runs the audit alone and leaves the saved benchmark intact. `./bench/run.sh` builds and measures in one step. Measurements replace files in `build/benchmark/` only after verification. `BQT_RUNS` and `BQT_GESTURES` accept even counts from 2 to 1000. To regenerate the report without launching Qt, use `./bench/report.sh build/benchmark/raw.csv`. Set `BQT_CAPTURE_DIR` to an empty directory for an optional preview sequence after the last measurement.

## Check the current checkout against Phase 8

```sh
./bench/run.sh --verify-current          # Software
./bench/run.sh --verify-current-metal    # Metal device required
```

Each command builds the pinned Phase 8 sources and the working tree, including local edits, in a separate cache directory. Both modules share one offscreen render target for the 92-frame Cabin audit above with animations enabled. The drawing records, labels and every pixel must match exactly. The Metal check also verifies the native rendering path and texture counts. These commands print the audit result and leave the timing reports untouched. They cover the original pointer gestures. Run the app tests in the [framework guide](../GUIDE.md) for keyboard and focus behavior.
