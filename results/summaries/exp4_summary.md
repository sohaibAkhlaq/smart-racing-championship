# Experiment 4 - Event Priority Queue

**Objective:** Measure insertion and extraction cost of the min-heap keyed by (triggerTime, priority, insertionSequence) as the event count grows, and verify deterministic ordering under timestamp ties, priority ties, lazy-deleted cancellations and expiry events.

**Environment:** Windows x64, MSVC (_MSC_VER=1950), C++ standard value 202002 (/std:c++20), optimisation /O2 (compile.bat), std::chrono::high_resolution_clock, single thread. Hardware threads reported: 16.
**CPU (from OS):** Intel64 Family 6 Model 154 Stepping 3, GenuineIntel.

**Input generation:** Seeded synthetic events with trigger times on a 0.1 s grid (so natural ties occur), priorities 1..6; scenarios: random, all-equal timestamps, all-equal timestamp+priority (pure insertion-sequence ties), 25% cancelled events, and every event followed by its own priority-0 expiry event 15 s later. n = 100..50000 (expiry scenario doubles the count).

**Procedure:** All events are inserted, then all are extracted; cancelled events are discarded on extraction (lazy deletion). 2 warm-up runs then 7 timed runs per row; timed region excludes graph/data generation, I/O and correctness checks, but includes the algorithm's own data-structure initialisation.

**Metrics:** insertion time, extraction time, total heap operations (sift comparisons+swaps counted by the heap), events fired, events discarded, and two untimed checks: output non-decreasing in the key, and identical to std::sort of the same key (reference).

## Results

| Scenario | Events | Cancelled | Expiry_events | Insert_mean_us | Insert_std_us | Extract_mean_us | Extract_std_us | Heap_ops | Fired_events | Discarded_by_lazy_deletion | Order_ok(time,prio,seq) | Matches_reference_sort |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| random | 100 | 0 | 0 | 2.171 | 0.175 | 5.929 | 0.103 | 1250 | 100 | 0 | PASS | PASS |
| random | 500 | 0 | 0 | 7.329 | 0.654 | 43.871 | 0.734 | 8547 | 500 | 0 | PASS | PASS |
| random | 1000 | 0 | 0 | 18.057 | 1.548 | 113.857 | 3.838 | 19171 | 1000 | 0 | PASS | PASS |
| random | 5000 | 0 | 0 | 141.757 | 28.845 | 833.500 | 22.222 | 119674 | 5000 | 0 | PASS | PASS |
| random | 10000 | 0 | 0 | 300.729 | 44.477 | 1916.086 | 57.496 | 259398 | 10000 | 0 | PASS | PASS |
| random | 50000 | 0 | 0 | 2981.443 | 565.757 | 13680.914 | 124.436 | 1530057 | 50000 | 0 | PASS | PASS |
| equal-timestamps | 100 | 0 | 0 | 2.343 | 0.963 | 4.614 | 0.125 | 1222 | 100 | 0 | PASS | PASS |
| equal-timestamps | 500 | 0 | 0 | 7.257 | 1.463 | 39.943 | 1.403 | 8423 | 500 | 0 | PASS | PASS |
| equal-timestamps | 1000 | 0 | 0 | 12.957 | 1.724 | 101.043 | 3.350 | 18802 | 1000 | 0 | PASS | PASS |
| equal-timestamps | 5000 | 0 | 0 | 144.443 | 71.149 | 737.086 | 24.484 | 117484 | 5000 | 0 | PASS | PASS |
| equal-timestamps | 10000 | 0 | 0 | 336.457 | 163.807 | 1641.229 | 42.050 | 255200 | 10000 | 0 | PASS | PASS |
| equal-timestamps | 50000 | 0 | 0 | 2473.571 | 89.753 | 10774.314 | 62.821 | 1508322 | 50000 | 0 | PASS | PASS |
| equal-time-and-priority | 100 | 0 | 0 | 1.800 | 0.193 | 5.371 | 0.045 | 1144 | 100 | 0 | PASS | PASS |
| equal-time-and-priority | 500 | 0 | 0 | 4.843 | 0.049 | 43.571 | 0.456 | 8010 | 500 | 0 | PASS | PASS |
| equal-time-and-priority | 1000 | 0 | 0 | 7.657 | 0.192 | 100.729 | 0.772 | 17965 | 1000 | 0 | PASS | PASS |
| equal-time-and-priority | 5000 | 0 | 0 | 37.729 | 1.797 | 668.700 | 6.314 | 113227 | 5000 | 0 | PASS | PASS |
| equal-time-and-priority | 10000 | 0 | 0 | 91.043 | 2.279 | 1479.057 | 10.652 | 246682 | 10000 | 0 | PASS | PASS |
| equal-time-and-priority | 50000 | 0 | 0 | 2616.429 | 660.142 | 10433.914 | 229.991 | 1466047 | 50000 | 0 | PASS | PASS |
| cancellations(25%) | 100 | 25 | 0 | 2.114 | 0.285 | 5.114 | 0.083 | 1259 | 75 | 25 | PASS | PASS |
| cancellations(25%) | 500 | 125 | 0 | 7.071 | 0.763 | 42.271 | 0.910 | 8572 | 375 | 125 | PASS | PASS |
| cancellations(25%) | 1000 | 250 | 0 | 17.257 | 1.736 | 111.100 | 1.376 | 19276 | 750 | 250 | PASS | PASS |
| cancellations(25%) | 5000 | 1250 | 0 | 126.229 | 2.608 | 832.600 | 13.204 | 119651 | 3750 | 1250 | PASS | PASS |
| cancellations(25%) | 10000 | 2500 | 0 | 280.343 | 5.489 | 1879.171 | 12.716 | 259588 | 7500 | 2500 | PASS | PASS |
| cancellations(25%) | 50000 | 12500 | 0 | 2824.371 | 280.907 | 13821.029 | 181.855 | 1529389 | 37500 | 12500 | PASS | PASS |
| expirations | 200 | 0 | 100 | 3.314 | 0.344 | 12.557 | 0.316 | 2874 | 200 | 0 | PASS | PASS |
| expirations | 1000 | 0 | 500 | 14.114 | 1.623 | 108.886 | 1.776 | 19037 | 1000 | 0 | PASS | PASS |
| expirations | 2000 | 0 | 1000 | 42.886 | 3.505 | 266.843 | 3.582 | 42160 | 2000 | 0 | PASS | PASS |
| expirations | 10000 | 0 | 5000 | 259.071 | 2.044 | 1880.914 | 12.907 | 257427 | 10000 | 0 | PASS | PASS |
| expirations | 20000 | 0 | 10000 | 1055.514 | 319.928 | 4333.000 | 105.646 | 555380 | 20000 | 0 | PASS | PASS |
| expirations | 100000 | 0 | 50000 | 7567.857 | 2183.205 | 40568.229 | 13565.231 | 3243978 | 100000 | 0 | PASS | PASS |

## Interpretation

Theory: insert and extract-min are O(log n) each, so n inserts and n extracts cost O(n log n). Observed: the heap-operation counter grows slightly faster than linearly with n and wall time grows a little faster still at the largest n (cache effects of the backing vector), consistent with n log n rather than a quadratic cost. In every scenario - random, all-equal timestamps, all-equal timestamp and priority (pure insertion-sequence ties), 25% cancelled, and events with their own expiry events - the extracted order was non-decreasing in (triggerTime, priority, insertionSequence) and identical to the std::sort reference, so ties resolve deterministically. Lazy deletion: a cancelled event costs one extraction (O(log n)) when it reaches the top and no work at cancel time; it is simple, but cancelled records stay in memory until popped (memory proportional to the number of cancellations), and the Discarded column equals the Cancelled column. Expiry events are ordinary heap entries with priority 0, so an expiring effect is removed before another event at the same timestamp.

## Limitations

Wall times of a few microseconds are near timer resolution; allocation behaviour of std::vector inside the heap affects insertion times at large n.

## Conclusion

The heap preserves the exact (triggerTime, priority, insertionSequence) order in all tested scenarios with O(log n) per operation.
