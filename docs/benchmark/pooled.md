# Cabin climate benchmark · Both sessions

[Method](../../bench/README.md) · [First session](results.md) · [Second session](../benchmark-repeat/results.md)

Runs 1–24 come from the first session and runs 25–72 from the second. All timed frames contribute to the percentiles.

**Phase 7 → Phase 8** on Metal with animations enabled. Times are in microseconds. Negative changes mean less time. Each pair matches the run, workload, gesture, tick and animation time.

## All animated frames

| GPU measure | Phase 7 → Phase 8 | Change |
| --- | ---: | ---: |
| Median | 100.8 → 92.3 | -8.4% |
| p95 | 143.0 → 122.5 | -14.3% |
| p99 | 603.5 → 553.6 | -8.3% |
| Maximum | 21976.6 → 1481.4 | -93.3% |

Across 39168 timed pairs, 36 Phase 7 frames and 4 Phase 8 frames exceeded 1 ms of GPU time. This pools all three controls, weighted by their frame counts.

## CPU per frame

| Workload | Frames per phase | Input median | Input p95 | Qt sync median | Qt sync p95 | Combined median | Change | Combined p95 | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 11520 | 1.1 → 1.1 | 31.2 → 31.1 | 1.5 → 1.1 | 7.8 → 6.5 | 2.6 → 2.2 | -17.4% | 37.0 → 35.7 | -3.6% |
| Dial | 13824 | 1.3 → 1.3 | 30.1 → 32.3 | 4.5 → 3.8 | 12.9 → 10.9 | 5.8 → 5.2 | -11.4% | 39.0 → 40.3 | +3.4% |
| Sync toggle | 13824 | 1.1 → 1.1 | 26.8 → 28.4 | 2.4 → 2.4 | 8.2 → 7.6 | 3.6 → 3.6 | +0.0% | 30.2 → 31.3 | +3.5% |

Combined CPU adds input or animation handling and Qt scene synchronization **within each frame** before computing statistics. These elapsed intervals cover part of the CPU work. They cannot establish CPU utilization.

## GPU per frame

| Workload | Timed pairs | Median | Change | p95 | Change | p99 | Change | Maximum | Frames over 1 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 11520 | 99.0 → 90.5 | -8.6% | 116.6 → 102.0 | -12.6% | 523.8 → 534.2 | +2.0% | 1486.7 → 930.6 | 5 → 0 |
| Dial | 13824 | 122.3 → 111.8 | -8.6% | 163.5 → 130.5 | -20.1% | 654.1 → 577.9 | -11.7% | 21976.6 → 1313.0 | 17 → 2 |
| Sync toggle | 13824 | 99.1 → 90.2 | -9.0% | 108.9 → 100.2 | -8.0% | 567.4 → 519.4 | -8.5% | 1703.0 → 1481.4 | 14 → 2 |

GPU times span the Metal command buffer, ending before the CPU reads the shared texture. Every frame pair requires two positive GPU times. The maximum is the slowest observed frame.

## GPU spikes

| Workload | Frames over 2 ms | Runs with fewer / equal / more frames over 2 ms | Frames over 1/60 s |
| --- | ---: | ---: | ---: |
| Fan | 0 → 0 | 0 / 72 / 0 | 0 → 0 |
| Dial | 1 → 0 | 1 / 71 / 0 | 1 → 0 |
| Sync toggle | 0 → 0 | 0 / 72 / 0 | 0 → 0 |
| All controls | 1 → 0 | 1 / 71 / 0 | 1 → 0 |

Counts compare Phase 8 with Phase 7 within each run. The 60 Hz budget is a reference for GPU time alone. This offscreen test does not measure dropped display frames.

## Complete gestures and frame capture

| Workload | Gesture pairs | GPU per gesture, median | Change | GPU per gesture, p95 | Wall per frame, median | Wall per frame, p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 1152 | 997.3 → 913.0 | -8.5% | 1752.3 → 1652.3 | 1105.3 → 1101.4 | 1665.2 → 1588.7 |
| Dial | 1152 | 1499.5 → 1354.9 | -9.6% | 2494.9 → 2130.6 | 1120.2 → 1143.0 | 1532.8 → 1521.0 |
| Sync toggle | 1152 | 1197.4 → 1094.0 | -8.6% | 2062.8 → 1839.5 | 1100.5 → 1099.3 | 1453.7 → 1395.3 |

Gesture totals sum GPU time for all ticks with complete timing in both phases. Wall time includes synchronous GPU readback. It overlaps CPU and GPU time and cannot establish display frame rate.

## Consistency across paired runs

| Workload | Lower CPU median | Lower GPU maximum | Median of GPU maxima | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 58/72 | 41/72 | 278.2 → 480.4 | +72.7% |
| Dial | 54/72 | 49/72 | 782.4 → 564.9 | -27.8% |
| Sync toggle | 36/72 | 38/72 | 456.1 → 509.8 | +11.8% |
| All controls | 44/72 | 47/72 | 827.0 → 826.1 | -0.1% |

Counts show runs with a strictly lower combined CPU median or GPU maximum in Phase 8. Each run contributes one maximum per phase if it has timed GPU pairs. The All controls row pools frames within each run before computing its median and maximum.

## Tap and animation CPU time

| Workload | Tap median | Change | Tap p95 | Change | Later ticks median | Change | Later ticks p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 34.8 → 34.6 | -0.6% | 66.9 → 72.2 | +7.9% | 2.5 → 2.1 | -18.0% | 10.6 → 9.2 |
| Dial | 39.0 → 41.2 | +5.7% | 75.5 → 75.3 | -0.2% | 5.6 → 5.0 | -10.4% | 17.0 → 15.1 |
| Sync toggle | 32.0 → 32.8 | +2.4% | 56.4 → 57.4 | +1.8% | 3.5 → 3.5 | +0.0% | 12.0 → 11.2 |

The tap includes press and release at tick zero. Later ticks advance the transition through settlement. Both include Qt synchronization.

## Tap CPU and GPU p99 by paired run

| Workload | Lower tap CPU median | Lower GPU p99 | Median of run GPU p99 values | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 30/72 | 53/72 | 131.1 → 113.6 | -13.3% |
| Dial | 29/72 | 54/72 | 196.5 → 142.3 | -27.6% |
| Sync toggle | 30/72 | 45/72 | 124.0 → 151.5 | +22.2% |
| All controls | 30/72 | 56/72 | 172.4 → 135.7 | -21.3% |

Counts show runs with a strictly lower value in Phase 8. Each run contributes one tap median and, where timed GPU pairs exist, one GPU p99 per phase. GPU p99 includes every tick. With complete timing, nearest-rank p99 for each control selects its second-slowest frame at 16 gestures per run and its slowest at eight. The GPU per frame table pools frames across runs.

## Distribution of GPU spikes

| Run numbers | Phase 7 over 1 ms | Phase 8 over 1 ms |
| --- | ---: | ---: |
| 1–36 | 31 | 3 |
| 37–72 | 5 | 1 |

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
| 25 | 112.3 → 94.4 | 166.4 → 126.2 | 104.2 → 102.0 |
| 26 | 120.4 → 96.8 | 143.6 → 131.8 | 106.6 → 96.8 |
| 27 | 118.6 → 100.5 | 163.6 → 126.8 | 110.5 → 97.1 |
| 28 | 109.8 → 99.4 | 144.6 → 134.1 | 106.9 → 95.5 |
| 29 | 102.2 → 92.8 | 147.8 → 124.0 | 106.2 → 92.5 |
| 30 | 102.7 → 90.9 | 150.6 → 125.7 | 106.5 → 92.1 |
| 31 | 101.5 → 292.4 | 324.6 → 775.8 | 197.1 → 129.8 |
| 32 | 109.8 → 91.9 | 147.4 → 123.9 | 101.7 → 94.5 |
| 33 | 110.2 → 92.2 | 159.4 → 114.8 | 107.1 → 93.7 |
| 34 | 109.4 → 92.2 | 133.8 → 124.5 | 107.2 → 92.6 |
| 35 | 109.4 → 104.1 | 141.7 → 125.7 | 106.2 → 91.8 |
| 36 | 109.0 → 92.4 | 153.8 → 123.4 | 106.0 → 92.2 |
| 37 | 109.0 → 92.2 | 144.6 → 114.5 | 107.3 → 92.1 |
| 38 | 110.2 → 92.1 | 148.6 → 126.1 | 106.5 → 91.4 |
| 39 | 108.4 → 92.5 | 142.0 → 121.2 | 107.7 → 96.4 |
| 40 | 101.7 → 92.5 | 130.5 → 122.8 | 101.4 → 94.8 |
| 41 | 109.8 → 92.6 | 148.0 → 122.6 | 107.2 → 91.6 |
| 42 | 109.1 → 91.7 | 142.1 → 124.2 | 106.3 → 91.5 |
| 43 | 109.6 → 91.6 | 140.9 → 125.6 | 106.3 → 93.4 |
| 44 | 312.3 → 92.4 | 150.5 → 114.8 | 102.1 → 91.9 |
| 45 | 109.1 → 248.6 | 142.1 → 631.5 | 106.5 → 556.3 |
| 46 | 108.6 → 93.4 | 145.2 → 124.5 | 108.9 → 97.4 |
| 47 | 109.1 → 91.8 | 139.9 → 124.0 | 107.2 → 91.8 |
| 48 | 109.7 → 92.2 | 143.8 → 125.3 | 106.6 → 92.6 |
| 49 | 112.5 → 105.7 | 479.9 → 129.9 | 504.0 → 608.2 |
| 50 | 194.2 → 792.7 | 586.1 → 561.5 | 663.5 → 590.1 |
| 51 | 450.0 → 534.2 | 823.1 → 236.2 | 331.1 → 108.1 |
| 52 | 250.1 → 129.0 | 178.4 → 173.8 | 483.7 → 269.3 |
| 53 | 713.2 → 235.3 | 169.8 → 178.7 | 496.5 → 390.1 |
| 54 | 335.5 → 261.0 | 174.5 → 146.2 | 175.4 → 220.2 |
| 55 | 123.1 → 250.4 | 265.2 → 298.7 | 242.4 → 227.6 |
| 56 | 222.9 → 145.5 | 183.8 → 428.4 | 118.9 → 251.6 |
| 57 | 290.2 → 197.7 | 287.9 → 269.8 | 149.7 → 121.0 |
| 58 | 362.9 → 448.8 | 366.5 → 366.8 | 247.7 → 110.8 |
| 59 | 604.5 → 204.1 | 347.4 → 257.0 | 630.5 → 580.6 |
| 60 | 341.9 → 248.6 | 373.8 → 269.2 | 185.0 → 165.0 |
| 61 | 163.0 → 715.4 | 801.0 → 469.8 | 606.8 → 410.7 |
| 62 | 573.1 → 101.1 | 637.0 → 138.5 | 103.8 → 119.5 |
| 63 | 648.8 → 104.6 | 148.8 → 134.7 | 109.2 → 94.6 |
| 64 | 105.7 → 92.6 | 164.4 → 117.5 | 107.5 → 95.9 |
| 65 | 106.9 → 97.2 | 165.6 → 128.1 | 105.2 → 97.0 |
| 66 | 110.2 → 96.6 | 150.8 → 124.9 | 106.8 → 101.6 |
| 67 | 102.9 → 100.4 | 166.7 → 124.5 | 106.5 → 98.8 |
| 68 | 120.8 → 94.5 | 146.8 → 122.8 | 108.9 → 98.2 |
| 69 | 120.8 → 100.2 | 153.2 → 131.0 | 104.0 → 94.1 |
| 70 | 120.5 → 101.4 | 160.4 → 125.5 | 109.0 → 96.2 |
| 71 | 115.1 → 101.0 | 169.1 → 128.5 | 111.8 → 96.2 |
| 72 | 101.0 → 91.2 | 159.4 → 115.1 | 105.4 → 91.0 |
| **Lower in Phase 8** | 62/72 | 62/72 | 66/72 |

Per-frame and gesture tables pool samples across runs. Percentiles use nearest rank. Changes use unrounded statistics.

## Mean work per frame

| Workload | Tile bytes | Mesh bytes | Changed text nodes | Changed nodes | Layout visits | Regions reused | Regions rebuilt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 0.00 → 0.00 | 499.80 → 459.00 | 0.10 → 0.10 | 0.95 → 0.95 | 1.20 → 1.20 | 3.90 → 3.90 | 0.10 → 0.10 |
| Dial | 0.00 → 0.00 | 3348.50 → 3348.50 | 0.08 → 0.08 | 4.08 → 4.08 | 0.67 → 0.67 | 3.92 → 3.92 | 0.08 → 0.08 |
| Sync toggle | 0.00 → 0.00 | 1320.00 → 1320.00 | 0.92 → 0.92 | 1.83 → 1.83 | 0.92 → 0.92 | 3.92 → 3.92 | 0.08 → 0.08 |

Byte counters measure emitted tiles, vertices and indices. Qt internal uploads and driver traffic are excluded.
