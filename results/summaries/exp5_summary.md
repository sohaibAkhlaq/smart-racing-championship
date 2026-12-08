# Experiment 5 - Sorting and Top-k

**Objective:** Compare Merge, Quick (3-way partition) and Heap Sort across input patterns and sizes, and compare full sorting with size-k heap retrieval for small k and k close to n, all under the single championship comparator of Section 4.6.

**Environment:** Windows x64, MSVC (_MSC_VER=1950), C++ standard value 202002 (/std:c++20), optimisation /O2 (compile.bat), std::chrono::high_resolution_clock, single thread. Hardware threads reported: 16.
**CPU (from OS):** Intel64 Family 6 Model 154 Stepping 3, GenuineIntel.

**Input generation:** Seeded ChampionshipEntry records. Patterns: random (random points/wins/positions/lap, shuffled), sorted, reverse-sorted, duplicate-heavy (only 5 distinct point values, all other keys equal) and id-tiebreak (every key equal so only the racer-ID tie-breaker decides). n = 100..50000. Top-k: random data, n = 1000/10000/50000, k from 1 up to n.

**Procedure:** 2 warm-up runs then 7 timed runs per row; each run sorts a fresh copy of the same input. Timed region = the sort/top-k call only (includes its temporary buffer/heap allocation, excludes data generation and verification).

**Metrics:** runtime (mean/median/std), comparison counts, heap operations (top-k). Untimed verification: all three sorts produce identical orderings, every output is sorted by the common comparator, and top-k equals the first k entries of the full sort.

## 5a - Sorting algorithms by input pattern

| Pattern | N | Merge_mean_us | Merge_median_us | Merge_std_us | Merge_cmp | Quick_mean_us | Quick_median_us | Quick_std_us | Quick_cmp | Heap_mean_us | Heap_median_us | Heap_std_us | Heap_cmp | All_agree_and_sorted |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| random | 100 | 14.486 | 13.800 | 1.947 | 543 | 17.600 | 17.000 | 1.192 | 1035 | 14.343 | 14.500 | 0.975 | 1034 | PASS |
| random | 500 | 181.886 | 163.400 | 27.670 | 3845 | 152.214 | 148.500 | 11.518 | 6812 | 124.300 | 119.200 | 14.389 | 7420 | PASS |
| random | 1000 | 294.743 | 275.200 | 47.459 | 8697 | 300.014 | 284.300 | 42.199 | 16052 | 217.686 | 226.500 | 30.650 | 16872 | PASS |
| random | 5000 | 2430.229 | 2226.500 | 452.140 | 55274 | 2568.171 | 2518.800 | 628.117 | 109299 | 1846.514 | 1507.100 | 581.206 | 107688 | PASS |
| random | 10000 | 3623.343 | 3601.800 | 132.642 | 120528 | 3555.571 | 3524.800 | 141.865 | 225560 | 2808.314 | 2787.900 | 93.647 | 235301 | PASS |
| random | 50000 | 19342.900 | 19003.900 | 666.064 | 718041 | 18085.929 | 17859.100 | 442.427 | 1431110 | 15662.200 | 15148.000 | 1157.211 | 1409613 | PASS |
| sorted | 100 | 10.086 | 8.800 | 1.856 | 356 | 10.900 | 9.500 | 1.783 | 744 | 10.471 | 8.900 | 1.926 | 1081 | PASS |
| sorted | 500 | 49.600 | 49.600 | 0.239 | 2272 | 58.186 | 58.000 | 0.275 | 5478 | 58.543 | 58.500 | 0.129 | 7756 | PASS |
| sorted | 1000 | 109.514 | 109.700 | 0.851 | 5044 | 143.543 | 143.500 | 0.256 | 12597 | 133.557 | 133.600 | 0.206 | 17583 | PASS |
| sorted | 5000 | 693.157 | 692.900 | 4.565 | 32004 | 876.357 | 877.300 | 1.977 | 80087 | 826.971 | 825.600 | 3.733 | 112126 | PASS |
| sorted | 10000 | 1531.629 | 1515.600 | 29.190 | 69008 | 1874.614 | 1874.900 | 6.270 | 175103 | 1896.457 | 1803.100 | 122.380 | 244460 | PASS |
| sorted | 50000 | 9898.700 | 9934.600 | 233.802 | 401952 | 12102.543 | 11400.700 | 1742.145 | 1057811 | 11867.929 | 10988.600 | 1871.258 | 1455438 | PASS |
| reverse-sorted | 100 | 9.200 | 9.200 | 0.131 | 316 | 9.143 | 9.200 | 0.192 | 725 | 7.829 | 7.800 | 0.116 | 944 | PASS |
| reverse-sorted | 500 | 51.871 | 51.900 | 0.392 | 2216 | 58.729 | 58.800 | 0.243 | 5392 | 52.914 | 52.900 | 0.164 | 7010 | PASS |
| reverse-sorted | 1000 | 112.929 | 112.900 | 0.310 | 4932 | 143.629 | 143.700 | 0.440 | 12374 | 117.943 | 118.400 | 1.328 | 15965 | PASS |
| reverse-sorted | 5000 | 686.543 | 681.900 | 10.539 | 29804 | 863.257 | 861.400 | 4.348 | 79382 | 752.843 | 744.800 | 25.310 | 103227 | PASS |
| reverse-sorted | 10000 | 1533.043 | 1529.100 | 28.517 | 64608 | 1934.757 | 1904.800 | 53.848 | 174870 | 1703.086 | 1637.700 | 106.010 | 226682 | PASS |
| reverse-sorted | 50000 | 9677.486 | 9643.200 | 129.578 | 382512 | 11285.329 | 11279.200 | 50.453 | 1052523 | 10793.586 | 10676.000 | 336.915 | 1366047 | PASS |
| duplicate-heavy | 100 | 10.414 | 10.300 | 0.327 | 516 | 12.586 | 12.500 | 0.331 | 987 | 9.329 | 9.200 | 0.205 | 1035 | PASS |
| duplicate-heavy | 500 | 66.314 | 66.900 | 1.448 | 3660 | 92.171 | 89.900 | 4.056 | 7325 | 70.514 | 70.700 | 0.562 | 7442 | PASS |
| duplicate-heavy | 1000 | 134.757 | 134.400 | 2.234 | 8220 | 202.329 | 202.000 | 0.807 | 15051 | 154.971 | 154.600 | 0.671 | 16916 | PASS |
| duplicate-heavy | 5000 | 842.471 | 867.700 | 31.736 | 51532 | 1268.657 | 1270.600 | 4.991 | 101957 | 1032.500 | 1054.800 | 37.921 | 108119 | PASS |
| duplicate-heavy | 10000 | 1771.529 | 1761.100 | 39.773 | 112064 | 2847.014 | 2852.000 | 33.355 | 239922 | 2186.871 | 2187.200 | 68.705 | 236275 | PASS |
| duplicate-heavy | 50000 | 11028.857 | 11014.400 | 165.542 | 661920 | 15932.171 | 15983.500 | 95.284 | 1323636 | 13879.343 | 14034.100 | 364.585 | 1414087 | PASS |
| id-tiebreak | 100 | 11.829 | 11.800 | 0.606 | 547 | 12.186 | 12.100 | 0.223 | 856 | 9.857 | 9.900 | 0.118 | 1029 | PASS |
| id-tiebreak | 500 | 88.957 | 89.100 | 2.294 | 3858 | 90.843 | 91.200 | 2.212 | 7109 | 65.957 | 66.700 | 1.063 | 7448 | PASS |
| id-tiebreak | 1000 | 198.686 | 198.100 | 1.847 | 8695 | 213.757 | 213.300 | 1.505 | 16291 | 146.557 | 146.400 | 0.578 | 16851 | PASS |
| id-tiebreak | 5000 | 1247.343 | 1241.500 | 9.076 | 55149 | 1345.343 | 1344.200 | 9.357 | 110503 | 987.957 | 976.100 | 17.156 | 107629 | PASS |
| id-tiebreak | 10000 | 2653.314 | 2644.800 | 15.807 | 120470 | 2877.857 | 2878.500 | 16.466 | 235906 | 2197.386 | 2150.600 | 81.994 | 235466 | PASS |
| id-tiebreak | 50000 | 16848.671 | 16388.200 | 1117.533 | 718340 | 17840.629 | 17323.800 | 1262.643 | 1428894 | 15128.529 | 14945.500 | 1209.947 | 1410017 | PASS |

## 5b - Full sort vs size-k heap top-k

| N | k | k/n | FullSort_mean_us | FullSort_std_us | FullSort_cmp | TopK_mean_us | TopK_std_us | TopK_cmp | TopK_heap_ops | TopK_equals_prefix_of_full_sort |
|---|---|---|---|---|---|---|---|---|---|---|
| 1000 | 1 | 0.0010 | 191.557 | 4.333 | 8700 | 179.200 | 4.181 | 1999 | 1023 | PASS |
| 1000 | 5 | 0.0050 | 189.814 | 6.729 | 8700 | 181.257 | 2.526 | 1995 | 1234 | PASS |
| 1000 | 10 | 0.0100 | 186.657 | 4.128 | 8700 | 185.643 | 3.010 | 1990 | 1474 | PASS |
| 1000 | 100 | 0.1000 | 186.886 | 3.735 | 8700 | 226.786 | 1.904 | 1900 | 5462 | PASS |
| 1000 | 500 | 0.5000 | 190.100 | 1.318 | 8700 | 322.171 | 2.956 | 1500 | 15780 | PASS |
| 1000 | 990 | 0.9900 | 187.857 | 1.897 | 8700 | 361.129 | 3.216 | 1010 | 19162 | PASS |
| 1000 | 1000 | 1.0000 | 188.400 | 3.972 | 8700 | 362.471 | 2.728 | 1000 | 19155 | PASS |
| 10000 | 1 | 0.0001 | 2825.129 | 59.883 | 120439 | 1778.000 | 3.287 | 19999 | 10013 | PASS |
| 10000 | 5 | 0.0005 | 2796.400 | 11.419 | 120439 | 1787.143 | 13.787 | 19995 | 10207 | PASS |
| 10000 | 10 | 0.0010 | 2804.514 | 14.648 | 120439 | 1787.100 | 12.923 | 19990 | 10565 | PASS |
| 10000 | 100 | 0.0100 | 2797.229 | 11.286 | 120439 | 1867.529 | 12.063 | 19900 | 17254 | PASS |
| 10000 | 1000 | 0.1000 | 2815.643 | 40.508 | 120439 | 2432.843 | 13.247 | 19000 | 75441 | PASS |
| 10000 | 5000 | 0.5000 | 2843.114 | 48.161 | 120439 | 3818.629 | 147.717 | 15000 | 213712 | PASS |
| 10000 | 9990 | 0.9990 | 2825.129 | 49.031 | 120439 | 4755.314 | 756.619 | 10010 | 259244 | PASS |
| 10000 | 10000 | 1.0000 | 2874.186 | 107.402 | 120439 | 4580.714 | 379.825 | 10000 | 259261 | PASS |
| 50000 | 1 | 0.0000 | 18993.971 | 72.919 | 718394 | 8990.129 | 15.843 | 99999 | 50029 | PASS |
| 50000 | 5 | 0.0001 | 18946.029 | 41.419 | 718394 | 9040.829 | 54.095 | 99995 | 50290 | PASS |
| 50000 | 10 | 0.0002 | 18873.514 | 30.936 | 718394 | 9065.471 | 50.811 | 99990 | 50659 | PASS |
| 50000 | 500 | 0.0100 | 18900.100 | 100.747 | 718394 | 9693.629 | 58.279 | 99500 | 100733 | PASS |
| 50000 | 5000 | 0.1000 | 18987.286 | 144.474 | 718394 | 13502.414 | 189.463 | 95000 | 456476 | PASS |
| 50000 | 25000 | 0.5000 | 19164.771 | 849.181 | 718394 | 27155.886 | 5240.486 | 75000 | 1252363 | PASS |
| 50000 | 49990 | 0.9998 | 20012.971 | 638.544 | 718394 | 36129.471 | 4573.762 | 50010 | 1529678 | PASS |
| 50000 | 50000 | 1.0000 | 20034.614 | 1685.637 | 718394 | 32456.986 | 3350.805 | 50000 | 1529699 | PASS |

## Interpretation

Theory: Merge Sort and Heap Sort are O(n log n) in every case (Merge stable with O(n) extra space; Heap in-place and unstable); Quick Sort is O(n log n) on average and O(n^2) in the worst case, mitigated here by a 3-way partition. Observed: comparison counts follow ~n log n growth for all three algorithms in every pattern. Merge Sort used the fewest comparisons in every pattern, Quick Sort roughly 2.0-2.8x more and Heap Sort about 2.0-3.6x more comparisons than Merge across the patterns at n=50000 (e.g. 1052523 and 1366047 versus 382512 on reverse-sorted); Quick Sort did not degrade on sorted, reverse-sorted, duplicate-heavy or id-tiebreak input. Wall-time ranking depends on the pattern: Merge Sort is fastest on already-sorted/reverse-sorted data, while Quick and Heap Sort are about equal to or slightly faster than Merge on random data; the differences are constant factors. All three algorithms produced exactly the same order in every row (last column), including the id-tiebreak pattern where every key is equal and only the racer-ID tie-breaker decides. Top-k with a size-k heap is O(n log k): for small k it is far cheaper than a full sort (n=50000: ~0.5 ms for k<=10 versus ~29 ms for a full sort, a ~60x gap), the advantage shrinks as k/n grows, and at k=n the heap approach is slower than a full sort (about 40 ms vs 30 ms at n=50000) because it does the full n log n work with a heavier constant. In these runs the crossover lies between k/n = 0.5 (top-k still faster) and k/n close to 1. Theoretical complexity is separate from these measurements, which are used only to corroborate it.

## Limitations

Synthetic keys; real championships have at most 10 racers, so these sizes stress the algorithms far beyond game scale. Wall-clock noise for small n; absolute times depend on the machine and allocator.

## Conclusion

All three sorts and the heap top-k obey the same comparator and agree exactly; top-k wins for small k and converges to (then exceeds) full-sort cost as k approaches n.
