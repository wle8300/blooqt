# Cabin climate benchmark

[Method](../../bench/README.md) · [Hardware and versions](system.txt) · [Raw samples](raw.csv)

**Phase 6 → Phase 7** on Metal with animations enabled. Times are in microseconds. Negative changes mean less time. Each pair matches the run, workload, gesture, tick and animation time.

## All animated frames

| GPU measure | Phase 6 → Phase 7 | Change |
| --- | ---: | ---: |
| Median | 104.4 → 105.2 | +0.8% |
| p95 | 1157.2 → 1320.2 | +14.1% |
| p99 | 2250.2 → 2262.8 | +0.6% |
| Maximum | 38319.9 → 38802.9 | +1.3% |

Across 13056 timed pairs, 794 Phase 6 frames and 955 Phase 7 frames exceeded 1 ms of GPU time. This pools all three controls, weighted by their frame counts.

## CPU per frame

| Workload | Frames per phase | Input median | Input p95 | Qt sync median | Qt sync p95 | Combined median | Change | Combined p95 | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 3840 | 9.5 → 9.8 | 124.9 → 116.1 | 14.7 → 15.6 | 43.3 → 48.4 | 25.7 → 27.2 | +6.2% | 174.4 → 178.6 | +2.4% |
| Dial | 4608 | 11.6 → 11.1 | 136.0 → 111.2 | 32.7 → 29.7 | 163.4 → 108.6 | 47.3 → 45.2 | -4.2% | 319.4 → 198.4 | -37.9% |
| Sync toggle | 4608 | 41.6 → 9.7 | 223.0 → 107.6 | 83.0 → 21.2 | 407.5 → 77.7 | 133.5 → 36.3 | -72.8% | 626.5 → 174.5 | -72.2% |

Combined CPU adds input or animation handling and Qt scene synchronization **within each frame** before computing statistics. These elapsed intervals cover part of the CPU work. They cannot establish CPU utilization.

## GPU per frame

| Workload | Timed pairs | Median | Change | p95 | Change | p99 | Change | Maximum | Frames over 1 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 3840 | 99.7 → 99.5 | -0.1% | 970.8 → 1196.0 | +23.2% | 1626.9 → 2090.2 | +28.5% | 3682.0 → 4120.0 | 186 → 238 |
| Dial | 4608 | 131.1 → 131.0 | -0.1% | 1414.5 → 1449.1 | +2.4% | 3027.2 → 2836.8 | -6.3% | 38319.9 → 38802.9 | 396 → 436 |
| Sync toggle | 4608 | 98.8 → 99.9 | +1.1% | 937.1 → 1176.6 | +25.6% | 1890.1 → 1745.8 | -7.6% | 20837.6 → 3083.9 | 212 → 281 |

GPU times span the Metal command buffer, ending before the CPU reads the shared texture. If either timestamp is unavailable the pair is omitted from GPU statistics. The maximum is the slowest observed frame.

## Complete gestures and frame capture

| Workload | Gesture pairs | GPU per gesture, median | Change | GPU per gesture, p95 | Wall per frame, median | Wall per frame, p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 384 | 1448.8 → 1831.9 | +26.4% | 4900.9 → 5513.4 | 4199.5 → 3728.8 | 18883.9 → 15419.4 |
| Dial | 384 | 3255.8 → 3439.5 | +5.6% | 11208.0 → 11062.0 | 4779.7 → 3679.3 | 25807.0 → 13391.5 |
| Sync toggle | 384 | 1967.2 → 2239.1 | +13.8% | 6737.5 → 5924.3 | 4490.5 → 3927.0 | 20751.6 → 15430.5 |

Gesture totals sum GPU time for all ticks with complete timing in both phases. Wall time includes synchronous GPU readback. It overlaps CPU and GPU time and cannot establish display frame rate.

## Consistency across paired runs

| Workload | Lower CPU median | Lower GPU maximum | Median of GPU maxima | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 11/24 | 8/24 | 1573.6 → 1940.1 | +23.3% |
| Dial | 13/24 | 12/24 | 2946.2 → 3041.7 | +3.2% |
| Sync toggle | 24/24 | 14/24 | 1860.6 → 1988.2 | +6.9% |
| All controls | 24/24 | 12/24 | 4454.0 → 3177.9 | -28.7% |

Counts show runs with a strictly lower combined CPU median or GPU maximum in Phase 7. Each run contributes one maximum per phase if it has timed GPU pairs. The All controls row pools frames within each run before computing its median and maximum.

## Tap and animation CPU time

| Workload | Tap median | Change | Tap p95 | Change | Later ticks median | Change | Later ticks p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 142.6 → 130.8 | -8.3% | 721.4 → 522.6 | -27.6% | 23.6 → 25.2 | +6.9% | 77.8 → 100.8 |
| Dial | 169.2 → 142.0 | -16.1% | 656.5 → 528.4 | -19.5% | 45.5 → 42.4 | -7.0% | 233.2 → 150.7 |
| Sync toggle | 117.1 → 106.9 | -8.7% | 515.2 → 380.8 | -26.1% | 135.1 → 33.6 | -75.1% | 639.0 → 130.9 |

The tap includes press and release at tick zero. Later ticks advance the transition through settlement. Both include Qt synchronization.

## Tap CPU and GPU p99 by paired run

| Workload | Lower tap CPU median | Lower GPU p99 | Median of run GPU p99 values | Change |
| --- | ---: | ---: | ---: | ---: |
| Fan | 16/24 | 9/24 | 1179.2 → 1604.0 | +36.0% |
| Dial | 20/24 | 11/24 | 1989.7 → 2340.6 | +17.6% |
| Sync toggle | 17/24 | 8/24 | 1446.6 → 1704.3 | +17.8% |
| All controls | 17/24 | 14/24 | 1725.5 → 1804.3 | +4.6% |

Counts show runs with a strictly lower value in Phase 7. Each run contributes one tap median and, where timed GPU pairs exist, one GPU p99 per phase. GPU p99 includes every tick. With complete timing, nearest-rank p99 for each control selects its second-slowest frame at 16 gestures per run and its slowest at eight. The GPU per frame table pools frames across runs.

## Distribution of GPU spikes

| Run numbers | Phase 6 over 1 ms | Phase 7 over 1 ms |
| --- | ---: | ---: |
| 1–12 | 425 | 405 |
| 13–24 | 369 | 550 |

This split shows whether spikes clustered in one half of the session. All runs contribute to the pooled statistics.

## GPU p95 by paired run

| Run | Fan | Dial | Sync toggle |
| --- | ---: | ---: | ---: |
| 1 | 1626.9 → 2310.6 | 2786.2 → 4520.6 | 2127.8 → 1440.4 |
| 2 | 1292.8 → 616.0 | 2396.7 → 1336.9 | 1174.2 → 912.9 |
| 3 | 1598.1 → 760.3 | 1463.4 → 1267.0 | 899.5 → 977.5 |
| 4 | 859.7 → 1409.2 | 2067.9 → 1652.4 | 1274.5 → 1321.0 |
| 5 | 1612.2 → 1004.0 | 1869.6 → 1714.1 | 927.9 → 1564.6 |
| 6 | 1103.6 → 984.6 | 1290.5 → 1455.5 | 1072.8 → 890.6 |
| 7 | 787.9 → 1579.1 | 3226.4 → 721.6 | 1454.2 → 573.5 |
| 8 | 255.4 → 2163.3 | 628.5 → 2084.3 | 349.9 → 108.7 |
| 9 | 291.7 → 676.1 | 266.1 → 849.9 | 188.5 → 181.2 |
| 10 | 108.5 → 103.0 | 155.4 → 148.4 | 101.0 → 102.1 |
| 11 | 121.5 → 298.8 | 968.4 → 179.6 | 119.4 → 657.6 |
| 12 | 105.2 → 103.7 | 291.1 → 151.7 | 128.9 → 103.5 |
| 13 | 102.4 → 102.8 | 459.0 → 192.1 | 171.8 → 464.2 |
| 14 | 342.0 → 101.5 | 149.5 → 148.4 | 1561.2 → 102.5 |
| 15 | 103.3 → 800.6 | 726.2 → 1498.8 | 2011.0 → 1433.2 |
| 16 | 1352.8 → 1443.0 | 1645.4 → 1438.0 | 1389.0 → 1329.0 |
| 17 | 1330.6 → 1457.0 | 1454.1 → 1457.6 | 1333.8 → 1331.2 |
| 18 | 1365.0 → 1447.6 | 1516.9 → 1602.8 | 869.1 → 1468.2 |
| 19 | 1374.5 → 1359.1 | 1488.2 → 1957.9 | 1396.6 → 1468.6 |
| 20 | 1366.9 → 1394.2 | 1766.5 → 1642.7 | 670.2 → 1366.8 |
| 21 | 437.4 → 105.0 | 346.4 → 601.1 | 494.4 → 610.5 |
| 22 | 104.6 → 106.0 | 658.1 → 256.7 | 103.7 → 123.4 |
| 23 | 103.2 → 101.9 | 1130.6 → 2454.8 | 450.8 → 852.3 |
| 24 | 400.6 → 1327.2 | 884.8 → 774.8 | 708.7 → 491.5 |
| **Lower in Phase 7** | 10/24 | 14/24 | 12/24 |

Per-frame and gesture tables pool samples across runs. Percentiles use nearest rank. Changes use unrounded statistics.

## Mean work per frame

| Workload | Tile bytes | Mesh bytes | Changed text nodes | Changed nodes | Layout visits | Regions reused | Regions rebuilt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fan | 0.00 → 0.00 | 499.80 → 499.80 | 0.10 → 0.10 | 0.95 → 0.95 | 1.20 → 1.20 | 3.90 → 3.90 | 0.10 → 0.10 |
| Dial | 0.00 → 0.00 | 3348.50 → 3348.50 | 0.08 → 0.08 | 4.08 → 4.08 | 0.67 → 0.67 | 3.92 → 3.92 | 0.08 → 0.08 |
| Sync toggle | 0.00 → 0.00 | 1408.00 → 1320.00 | 0.92 → 0.92 | 2.75 → 1.83 | 11.00 → 0.92 | 3.00 → 3.92 | 1.00 → 0.08 |

Byte counters measure emitted tiles, vertices and indices. Qt internal uploads and driver traffic are excluded.
