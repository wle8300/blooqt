# Cabin climate benchmark

[Method](../../bench/README.md) · [Hardware and versions](system.txt) · [Raw samples](raw.csv)

**Phase 7 → Phase 8** on Metal with animations enabled. Times are in microseconds. Negative changes mean less time. Each pair matches the run, workload, gesture, tick and animation time.

## All animated frames

| GPU measure | Phase 7 → Phase 8 | Change |
| --- | ---: | ---: |
| Median | 100.6 → 92.6 | -8.0% |
| p95 | 132.4 → 116.8 | -11.8% |
| p99 | 344.2 → 270.1 | -21.5% |
| Maximum | 21976.6 → 1451.1 | -93.4% |

Across 13056 timed pairs, 31 Phase 7 frames and 3 Phase 8 frames exceeded 1 ms of GPU time. This pools all three controls, weighted by their frame counts.

## CPU per frame

| Workload | Frames per phase | Input median | Input p95 | Qt sync median | Qt sync p95 | Combined median | Change | Combined p95 | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 3840 | 1.0 → 1.1 | 26.2 → 28.2 | 1.5 → 1.1 | 5.7 → 5.8 | 2.5 → 2.2 | -13.1% | 30.6 → 32.4 | +5.7% |
| Dial | 4608 | 1.3 → 1.4 | 31.5 → 31.7 | 4.4 → 3.7 | 13.5 → 10.3 | 5.8 → 5.1 | -10.9% | 42.1 → 40.2 | -4.5% |
| Sync toggle | 4608 | 1.1 → 1.2 | 26.6 → 28.5 | 2.3 → 2.3 | 10.5 → 6.4 | 3.5 → 3.6 | +3.6% | 30.5 → 30.5 | +0.0% |

Combined CPU adds input or animation handling and Qt scene synchronization **within each frame** before computing statistics. These elapsed intervals cover part of the CPU work. They cannot establish CPU utilization.

## GPU per frame

| Workload | Timed pairs | Median | Change | p95 | Change | p99 | Change | Maximum | Frames over 1 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 3840 | 99.6 → 91.1 | -8.5% | 114.9 → 100.8 | -12.2% | 139.1 → 313.1 | +125.1% | 1141.8 → 880.4 | 1 → 0 |
| Dial | 4608 | 122.0 → 111.8 | -8.4% | 156.5 → 132.0 | -15.7% | 437.3 → 383.2 | -12.4% | 21976.6 → 1313.0 | 16 → 2 |
| Sync toggle | 4608 | 99.6 → 90.5 | -9.2% | 107.1 → 99.1 | -7.5% | 470.0 → 142.8 | -69.6% | 1703.0 → 1451.1 | 14 → 1 |

GPU times span the Metal command buffer, ending before the CPU reads the shared texture. Every frame pair requires two positive GPU times. The maximum is the slowest observed frame.

## GPU spikes

| Workload | Frames over 2 ms | Runs with fewer / equal / more frames over 2 ms | Frames over 1/60 s |
| --- | ---: | ---: | ---: |
| Fan | 0 → 0 | 0 / 24 / 0 | 0 → 0 |
| Dial | 1 → 0 | 1 / 23 / 0 | 1 → 0 |
| Sync toggle | 0 → 0 | 0 / 24 / 0 | 0 → 0 |
| All controls | 1 → 0 | 1 / 23 / 0 | 1 → 0 |

Counts compare Phase 8 with Phase 7 within each run. The 60 Hz budget is a reference for GPU time alone. This offscreen test does not measure dropped display frames.

## Complete gestures and frame capture

| Workload | Gesture pairs | GPU per gesture, median | Change | GPU per gesture, p95 | Wall per frame, median | Wall per frame, p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 384 | 995.2 → 915.5 | -8.0% | 1199.0 → 1398.0 | 1105.4 → 1107.7 | 1294.0 → 1406.5 |
| Dial | 384 | 1477.8 → 1350.6 | -8.6% | 2294.7 → 2037.8 | 1121.0 → 1145.5 | 1472.1 → 1447.5 |
| Sync toggle | 384 | 1194.2 → 1093.9 | -8.4% | 2171.8 → 1406.6 | 1106.5 → 1103.1 | 1569.8 → 1275.8 |

Gesture totals sum GPU time for all ticks with complete timing in both phases. Wall time includes synchronous GPU readback. It overlaps CPU and GPU time and cannot establish display frame rate.

## Consistency across paired runs

| Workload | Lower CPU median | Lower GPU maximum | Median of GPU maxima | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 18/24 | 17/24 | 133.4 → 317.0 | +137.6% |
| Dial | 16/24 | 15/24 | 740.4 → 231.1 | -68.8% |
| Sync toggle | 9/24 | 11/24 | 146.8 → 253.0 | +72.4% |
| All controls | 14/24 | 13/24 | 796.4 → 801.1 | +0.6% |

Counts show runs with a strictly lower combined CPU median or GPU maximum in Phase 8. Each run contributes one maximum per phase if it has timed GPU pairs. The All controls row pools frames within each run before computing its median and maximum.

## Tap and animation CPU time

| Workload | Tap median | Change | Tap p95 | Change | Later ticks median | Change | Later ticks p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 29.7 → 31.6 | +6.5% | 59.0 → 63.8 | +8.2% | 2.5 → 2.1 | -13.6% | 7.2 → 8.0 |
| Dial | 41.3 → 40.5 | -1.7% | 79.0 → 80.7 | +2.1% | 5.6 → 5.0 | -10.4% | 17.7 → 14.2 |
| Sync toggle | 30.3 → 31.7 | +4.7% | 59.9 → 52.8 | -11.9% | 3.4 → 3.5 | +4.9% | 15.9 → 9.4 |

The tap includes press and release at tick zero. Later ticks advance the transition through settlement. Both include Qt synchronization.

## Tap CPU and GPU p99 by paired run

| Workload | Lower tap CPU median | Lower GPU p99 | Median of run GPU p99 values | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 11/24 | 20/24 | 122.8 → 110.1 | -10.3% |
| Dial | 14/24 | 18/24 | 177.2 → 136.8 | -22.8% |
| Sync toggle | 10/24 | 17/24 | 122.0 → 117.1 | -4.0% |
| All controls | 12/24 | 19/24 | 164.6 → 135.5 | -17.7% |

Counts show runs with a strictly lower value in Phase 8. Each run contributes one tap median and, where timed GPU pairs exist, one GPU p99 per phase. GPU p99 includes every tick. With complete timing, nearest-rank p99 for each control selects its second-slowest frame at 16 gestures per run and its slowest at eight. The GPU per frame table pools frames across runs.

## Distribution of GPU spikes

| Run numbers | Phase 7 over 1 ms | Phase 8 over 1 ms |
| --- | ---: | ---: |
| 1–12 | 30 | 3 |
| 13–24 | 1 | 0 |

This split shows whether spikes clustered in one half of the session. All runs contribute to the pooled statistics.

## GPU p95 by paired run

| Run | Fan | Dial | Sync toggle |
| --- | ---: | ---: | ---: |
| 1 | 107.5 → 100.8 | 138.4 → 133.1 | 102.5 → 97.9 |
| 2 | 113.9 → 98.4 | 143.1 → 124.2 | 112.2 → 94.9 |
| 3 | 111.4 → 99.3 | 160.5 → 128.3 | 108.1 → 98.5 |
| 4 | 100.6 → 99.0 | 126.5 → 126.5 | 102.9 → 98.5 |
| 5 | 107.1 → 102.1 | 159.8 → 126.5 | 107.0 → 94.6 |
| 6 | 120.8 → 93.8 | 158.2 → 132.3 | 104.9 → 99.9 |
| 7 | 114.0 → 94.7 | 154.8 → 573.2 | 106.1 → 101.2 |
| 8 | 113.0 → 95.8 | 152.1 → 130.3 | 107.0 → 100.5 |
| 9 | 102.8 → 94.1 | 158.3 → 115.4 | 105.6 → 93.3 |
| 10 | 112.6 → 100.5 | 1159.7 → 125.8 | 1145.9 → 96.6 |
| 11 | 276.4 → 519.5 | 536.4 → 115.5 | 538.8 → 100.2 |
| 12 | 159.8 → 300.6 | 160.7 → 274.0 | 109.6 → 98.8 |
| 13 | 102.0 → 95.1 | 148.6 → 132.4 | 106.9 → 99.4 |
| 14 | 116.7 → 101.9 | 161.8 → 132.6 | 103.1 → 101.7 |
| 15 | 121.0 → 99.7 | 137.4 → 131.0 | 102.1 → 100.0 |
| 16 | 120.2 → 94.2 | 149.2 → 126.6 | 106.2 → 101.1 |
| 17 | 102.5 → 94.2 | 160.6 → 131.5 | 104.6 → 100.3 |
| 18 | 114.1 → 217.2 | 146.0 → 732.5 | 106.8 → 307.3 |
| 19 | 109.6 → 94.2 | 147.9 → 122.6 | 102.9 → 99.9 |
| 20 | 108.8 → 93.5 | 148.2 → 125.0 | 102.7 → 99.2 |
| 21 | 112.8 → 98.1 | 149.2 → 122.3 | 107.1 → 101.0 |
| 22 | 115.0 → 98.5 | 150.0 → 130.8 | 105.6 → 101.2 |
| 23 | 117.5 → 94.2 | 143.6 → 129.5 | 102.4 → 96.8 |
| 24 | 112.6 → 100.2 | 151.5 → 132.5 | 105.0 → 95.1 |
| **Lower in Phase 8** | 21/24 | 20/24 | 23/24 |

Per-frame and gesture tables pool samples across runs. Percentiles use nearest rank. Changes use unrounded statistics.

## Mean work per frame

| Workload | Tile bytes | Mesh bytes | Changed text nodes | Changed nodes | Layout visits | Regions reused | Regions rebuilt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 0.00 → 0.00 | 499.80 → 459.00 | 0.10 → 0.10 | 0.95 → 0.95 | 1.20 → 1.20 | 3.90 → 3.90 | 0.10 → 0.10 |
| Dial | 0.00 → 0.00 | 3348.50 → 3348.50 | 0.08 → 0.08 | 4.08 → 4.08 | 0.67 → 0.67 | 3.92 → 3.92 | 0.08 → 0.08 |
| Sync toggle | 0.00 → 0.00 | 1320.00 → 1320.00 | 0.92 → 0.92 | 1.83 → 1.83 | 0.92 → 0.92 | 3.92 → 3.92 | 0.08 → 0.08 |

Byte counters measure emitted tiles, vertices and indices. Qt internal uploads and driver traffic are excluded.
