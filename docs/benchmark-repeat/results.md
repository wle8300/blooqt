# Cabin climate benchmark

[Method](../../bench/README.md) · [Hardware and versions](system.txt) · [Raw samples](raw.csv)

**Phase 7 → Phase 8** on Metal with animations enabled. Times are in microseconds. Negative changes mean less time. Each pair matches the run, workload, gesture, tick and animation time.

## All animated frames

| GPU measure | Phase 7 → Phase 8 | Change |
| --- | ---: | ---: |
| Median | 100.8 → 92.0 | -8.7% |
| p95 | 146.8 → 123.9 | -15.6% |
| p99 | 654.1 → 608.2 | -7.0% |
| Maximum | 1486.7 → 1481.4 | -0.4% |

Across 26112 timed pairs, 5 Phase 7 frames and 1 Phase 8 frames exceeded 1 ms of GPU time. This pools all three controls, weighted by their frame counts.

## CPU per frame

| Workload | Frames per phase | Input median | Input p95 | Qt sync median | Qt sync p95 | Combined median | Change | Combined p95 | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 7680 | 1.1 → 1.1 | 34.7 → 34.0 | 1.6 → 1.1 | 8.6 → 6.8 | 2.7 → 2.2 | -20.0% | 40.8 → 38.5 | -5.6% |
| Dial | 9216 | 1.4 → 1.3 | 29.4 → 32.5 | 4.5 → 3.9 | 12.7 → 11.2 | 5.9 → 5.2 | -11.4% | 37.5 → 40.3 | +7.4% |
| Sync toggle | 9216 | 1.2 → 1.1 | 27.0 → 28.2 | 2.4 → 2.4 | 7.2 → 8.2 | 3.7 → 3.6 | -2.3% | 30.0 → 31.8 | +6.3% |

Combined CPU adds input or animation handling and Qt scene synchronization **within each frame** before computing statistics. These elapsed intervals cover part of the CPU work. They cannot establish CPU utilization.

## GPU per frame

| Workload | Timed pairs | Median | Change | p95 | Change | p99 | Change | Maximum | Frames over 1 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 7680 | 98.8 → 90.3 | -8.6% | 119.8 → 104.5 | -12.7% | 670.0 → 634.3 | -5.3% | 1486.7 → 930.6 | 4 → 0 |
| Dial | 9216 | 122.5 → 111.8 | -8.8% | 168.8 → 129.2 | -23.4% | 688.4 → 640.1 | -7.0% | 1141.4 → 893.9 | 1 → 0 |
| Sync toggle | 9216 | 99.0 → 90.2 | -8.9% | 110.0 → 101.5 | -7.7% | 580.6 → 583.1 | +0.4% | 898.3 → 1481.4 | 0 → 1 |

GPU times span the Metal command buffer, ending before the CPU reads the shared texture. Every frame pair requires two positive GPU times. The maximum is the slowest observed frame.

## GPU spikes

| Workload | Frames over 2 ms | Runs with fewer / equal / more frames over 2 ms | Frames over 1/60 s |
| --- | ---: | ---: | ---: |
| Fan | 0 → 0 | 0 / 48 / 0 | 0 → 0 |
| Dial | 0 → 0 | 0 / 48 / 0 | 0 → 0 |
| Sync toggle | 0 → 0 | 0 / 48 / 0 | 0 → 0 |
| All controls | 0 → 0 | 0 / 48 / 0 | 0 → 0 |

Counts compare Phase 8 with Phase 7 within each run. The 60 Hz budget is a reference for GPU time alone. This offscreen test does not measure dropped display frames.

## Complete gestures and frame capture

| Workload | Gesture pairs | GPU per gesture, median | Change | GPU per gesture, p95 | Wall per frame, median | Wall per frame, p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 768 | 1000.0 → 909.0 | -9.1% | 1839.9 → 1681.2 | 1105.2 → 1098.0 | 1869.3 → 1674.8 |
| Dial | 768 | 1513.6 → 1357.3 | -10.3% | 2540.9 → 2147.5 | 1119.8 → 1141.5 | 1565.6 → 1552.8 |
| Sync toggle | 768 | 1199.7 → 1094.0 | -8.8% | 1992.0 → 1870.8 | 1097.0 → 1096.8 | 1395.0 → 1461.8 |

Gesture totals sum GPU time for all ticks with complete timing in both phases. Wall time includes synchronous GPU readback. It overlaps CPU and GPU time and cannot establish display frame rate.

## Consistency across paired runs

| Workload | Lower CPU median | Lower GPU maximum | Median of GPU maxima | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 40/48 | 24/48 | 520.9 → 653.8 | +25.5% |
| Dial | 38/48 | 34/48 | 797.4 → 704.9 | -11.6% |
| Sync toggle | 27/48 | 27/48 | 621.3 → 577.0 | -7.1% |
| All controls | 30/48 | 34/48 | 852.9 → 838.5 | -1.7% |

Counts show runs with a strictly lower combined CPU median or GPU maximum in Phase 8. Each run contributes one maximum per phase if it has timed GPU pairs. The All controls row pools frames within each run before computing its median and maximum.

## Tap and animation CPU time

| Workload | Tap median | Change | Tap p95 | Change | Later ticks median | Change | Later ticks p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 38.1 → 37.4 | -2.0% | 72.0 → 76.1 | +5.8% | 2.6 → 2.1 | -19.4% | 12.4 → 9.9 |
| Dial | 38.1 → 41.6 | +9.2% | 73.2 → 72.1 | -1.5% | 5.7 → 5.0 | -11.0% | 16.6 → 15.6 |
| Sync toggle | 33.2 → 33.5 | +0.7% | 56.0 → 58.4 | +4.2% | 3.6 → 3.5 | -2.3% | 10.5 → 11.8 |

The tap includes press and release at tick zero. Later ticks advance the transition through settlement. Both include Qt synchronization.

## Tap CPU and GPU p99 by paired run

| Workload | Lower tap CPU median | Lower GPU p99 | Median of run GPU p99 values | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 19/48 | 33/48 | 263.4 → 117.7 | -55.3% |
| Dial | 15/48 | 36/48 | 212.3 → 166.2 | -21.7% |
| Sync toggle | 20/48 | 28/48 | 151.6 → 270.7 | +78.6% |
| All controls | 18/48 | 37/48 | 173.9 → 136.4 | -21.6% |

Counts show runs with a strictly lower value in Phase 8. Each run contributes one tap median and, where timed GPU pairs exist, one GPU p99 per phase. GPU p99 includes every tick. With complete timing, nearest-rank p99 for each control selects its second-slowest frame at 16 gestures per run and its slowest at eight. The GPU per frame table pools frames across runs.

## Distribution of GPU spikes

| Run numbers | Phase 7 over 1 ms | Phase 8 over 1 ms |
| --- | ---: | ---: |
| 1–24 | 2 | 1 |
| 25–48 | 3 | 0 |

This split shows whether spikes clustered in one half of the session. All runs contribute to the pooled statistics.

## GPU p95 by paired run

| Run | Fan | Dial | Sync toggle |
| --- | ---: | ---: | ---: |
| 1 | 112.3 → 94.4 | 166.4 → 126.2 | 104.2 → 102.0 |
| 2 | 120.4 → 96.8 | 143.6 → 131.8 | 106.6 → 96.8 |
| 3 | 118.6 → 100.5 | 163.6 → 126.8 | 110.5 → 97.1 |
| 4 | 109.8 → 99.4 | 144.6 → 134.1 | 106.9 → 95.5 |
| 5 | 102.2 → 92.8 | 147.8 → 124.0 | 106.2 → 92.5 |
| 6 | 102.7 → 90.9 | 150.6 → 125.7 | 106.5 → 92.1 |
| 7 | 101.5 → 292.4 | 324.6 → 775.8 | 197.1 → 129.8 |
| 8 | 109.8 → 91.9 | 147.4 → 123.9 | 101.7 → 94.5 |
| 9 | 110.2 → 92.2 | 159.4 → 114.8 | 107.1 → 93.7 |
| 10 | 109.4 → 92.2 | 133.8 → 124.5 | 107.2 → 92.6 |
| 11 | 109.4 → 104.1 | 141.7 → 125.7 | 106.2 → 91.8 |
| 12 | 109.0 → 92.4 | 153.8 → 123.4 | 106.0 → 92.2 |
| 13 | 109.0 → 92.2 | 144.6 → 114.5 | 107.3 → 92.1 |
| 14 | 110.2 → 92.1 | 148.6 → 126.1 | 106.5 → 91.4 |
| 15 | 108.4 → 92.5 | 142.0 → 121.2 | 107.7 → 96.4 |
| 16 | 101.7 → 92.5 | 130.5 → 122.8 | 101.4 → 94.8 |
| 17 | 109.8 → 92.6 | 148.0 → 122.6 | 107.2 → 91.6 |
| 18 | 109.1 → 91.7 | 142.1 → 124.2 | 106.3 → 91.5 |
| 19 | 109.6 → 91.6 | 140.9 → 125.6 | 106.3 → 93.4 |
| 20 | 312.3 → 92.4 | 150.5 → 114.8 | 102.1 → 91.9 |
| 21 | 109.1 → 248.6 | 142.1 → 631.5 | 106.5 → 556.3 |
| 22 | 108.6 → 93.4 | 145.2 → 124.5 | 108.9 → 97.4 |
| 23 | 109.1 → 91.8 | 139.9 → 124.0 | 107.2 → 91.8 |
| 24 | 109.7 → 92.2 | 143.8 → 125.3 | 106.6 → 92.6 |
| 25 | 112.5 → 105.7 | 479.9 → 129.9 | 504.0 → 608.2 |
| 26 | 194.2 → 792.7 | 586.1 → 561.5 | 663.5 → 590.1 |
| 27 | 450.0 → 534.2 | 823.1 → 236.2 | 331.1 → 108.1 |
| 28 | 250.1 → 129.0 | 178.4 → 173.8 | 483.7 → 269.3 |
| 29 | 713.2 → 235.3 | 169.8 → 178.7 | 496.5 → 390.1 |
| 30 | 335.5 → 261.0 | 174.5 → 146.2 | 175.4 → 220.2 |
| 31 | 123.1 → 250.4 | 265.2 → 298.7 | 242.4 → 227.6 |
| 32 | 222.9 → 145.5 | 183.8 → 428.4 | 118.9 → 251.6 |
| 33 | 290.2 → 197.7 | 287.9 → 269.8 | 149.7 → 121.0 |
| 34 | 362.9 → 448.8 | 366.5 → 366.8 | 247.7 → 110.8 |
| 35 | 604.5 → 204.1 | 347.4 → 257.0 | 630.5 → 580.6 |
| 36 | 341.9 → 248.6 | 373.8 → 269.2 | 185.0 → 165.0 |
| 37 | 163.0 → 715.4 | 801.0 → 469.8 | 606.8 → 410.7 |
| 38 | 573.1 → 101.1 | 637.0 → 138.5 | 103.8 → 119.5 |
| 39 | 648.8 → 104.6 | 148.8 → 134.7 | 109.2 → 94.6 |
| 40 | 105.7 → 92.6 | 164.4 → 117.5 | 107.5 → 95.9 |
| 41 | 106.9 → 97.2 | 165.6 → 128.1 | 105.2 → 97.0 |
| 42 | 110.2 → 96.6 | 150.8 → 124.9 | 106.8 → 101.6 |
| 43 | 102.9 → 100.4 | 166.7 → 124.5 | 106.5 → 98.8 |
| 44 | 120.8 → 94.5 | 146.8 → 122.8 | 108.9 → 98.2 |
| 45 | 120.8 → 100.2 | 153.2 → 131.0 | 104.0 → 94.1 |
| 46 | 120.5 → 101.4 | 160.4 → 125.5 | 109.0 → 96.2 |
| 47 | 115.1 → 101.0 | 169.1 → 128.5 | 111.8 → 96.2 |
| 48 | 101.0 → 91.2 | 159.4 → 115.1 | 105.4 → 91.0 |
| **Lower in Phase 8** | 41/48 | 42/48 | 43/48 |

Per-frame and gesture tables pool samples across runs. Percentiles use nearest rank. Changes use unrounded statistics.

## Mean work per frame

| Workload | Tile bytes | Mesh bytes | Changed text nodes | Changed nodes | Layout visits | Regions reused | Regions rebuilt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 0.00 → 0.00 | 499.80 → 459.00 | 0.10 → 0.10 | 0.95 → 0.95 | 1.20 → 1.20 | 3.90 → 3.90 | 0.10 → 0.10 |
| Dial | 0.00 → 0.00 | 3348.50 → 3348.50 | 0.08 → 0.08 | 4.08 → 4.08 | 0.67 → 0.67 | 3.92 → 3.92 | 0.08 → 0.08 |
| Sync toggle | 0.00 → 0.00 | 1320.00 → 1320.00 | 0.92 → 0.92 | 1.83 → 1.83 | 0.92 → 0.92 | 3.92 → 3.92 | 0.08 → 0.08 |

Byte counters measure emitted tiles, vertices and indices. Qt internal uploads and driver traffic are excluded.
