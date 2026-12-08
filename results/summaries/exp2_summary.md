# Experiment 2 - Dijkstra and A*

**Objective:** Compare Dijkstra and A* (Euclidean admissible heuristic scaled by the minimum cost-per-distance ratio) for runtime, expanded vertices, relaxed edges, heap operations and final scalar cost.

**Environment:** Windows x64, MSVC (_MSC_VER=1950), C++ standard value 202002 (/std:c++20), optimisation /O2 (compile.bat), std::chrono::high_resolution_clock, single thread. Hardware threads reported: 16.
**CPU (from OS):** Intel64 Family 6 Model 154 Stepping 3, GenuineIntel.

**Input generation:** (a) the three real circuits (coordinates and edge attributes from config/circuits/*.json), routing the ordered lap start->CP1..CP10->start with each of the four presets using the same planCheckpointRoute functions the game uses; (b) synthetic random geometric graphs with V=100..5000, E=3V (edge length = Euclidean length, so the heuristic is admissible). Costs use the normalised scalar cost of config/game_rules.json.

**Procedure:** Both algorithms run on identical graphs; heap operations are read from the algorithms' own counters. 2 warm-up runs then 7 timed runs per row; timed region excludes graph/data generation, I/O and correctness checks, but includes the algorithm's own data-structure initialisation.

**Metrics:** runtime (mean/median/std), expanded vertices, relaxed edges, heap operations, final path cost, equality of costs, and whether A* expanded fewer/equal/more vertices.

## Results

| Instance | Preset | V | E | Dij_mean_us | Dij_median_us | Dij_std_us | Dij_expanded | Dij_relaxed | Dij_heap_ops | Dij_cost | AStar_mean_us | AStar_median_us | AStar_std_us | AStar_expanded | AStar_relaxed | AStar_heap_ops | AStar_cost | Cost_equal | AStar_vs_Dij_expansions |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Circuit1-checkpoint-lap | Balanced | 44 | 54 | 35.943 | 35.100 | 2.548 | 44 | 75 | 256 | 17.066800 | 54.414 | 54.500 | 0.685 | 18 | 38 | 99 | 17.066800 | 1 | fewer |
| Circuit1-checkpoint-lap | Speed | 44 | 54 | 36.100 | 34.600 | 3.757 | 44 | 75 | 256 | 18.686050 | 55.757 | 54.600 | 3.280 | 18 | 38 | 99 | 18.686050 | 1 | fewer |
| Circuit1-checkpoint-lap | Economy | 44 | 54 | 35.757 | 35.700 | 0.118 | 46 | 77 | 267 | 17.133350 | 54.543 | 53.900 | 1.583 | 18 | 38 | 99 | 17.133350 | 1 | fewer |
| Circuit1-checkpoint-lap | Safety | 44 | 54 | 34.757 | 34.700 | 0.311 | 46 | 79 | 278 | 11.265000 | 57.229 | 57.300 | 0.310 | 26 | 49 | 151 | 11.265000 | 1 | fewer |
| Circuit2-checkpoint-lap | Balanced | 42 | 51 | 41.929 | 41.100 | 2.132 | 47 | 75 | 265 | 18.842300 | 52.671 | 52.700 | 0.225 | 18 | 38 | 99 | 18.842300 | 1 | fewer |
| Circuit2-checkpoint-lap | Speed | 42 | 51 | 41.200 | 41.000 | 0.719 | 47 | 75 | 265 | 20.639000 | 56.029 | 52.900 | 7.836 | 18 | 38 | 99 | 20.639000 | 1 | fewer |
| Circuit2-checkpoint-lap | Economy | 42 | 51 | 40.929 | 40.900 | 0.345 | 47 | 75 | 267 | 18.936400 | 53.043 | 52.500 | 1.265 | 18 | 38 | 99 | 18.936400 | 1 | fewer |
| Circuit2-checkpoint-lap | Safety | 42 | 51 | 38.786 | 38.500 | 0.649 | 41 | 66 | 217 | 11.885950 | 53.186 | 52.700 | 1.175 | 18 | 38 | 99 | 11.885950 | 1 | fewer |
| Circuit3-checkpoint-lap | Balanced | 41 | 49 | 37.143 | 36.700 | 1.177 | 44 | 72 | 258 | 18.664900 | 52.443 | 51.900 | 2.247 | 18 | 37 | 96 | 18.664900 | 1 | fewer |
| Circuit3-checkpoint-lap | Speed | 41 | 49 | 38.643 | 37.900 | 1.201 | 44 | 72 | 258 | 20.483100 | 55.429 | 54.900 | 2.015 | 18 | 37 | 94 | 20.483100 | 1 | fewer |
| Circuit3-checkpoint-lap | Economy | 41 | 49 | 42.886 | 42.400 | 1.218 | 44 | 72 | 260 | 18.702200 | 59.943 | 60.100 | 2.104 | 18 | 37 | 96 | 18.702200 | 1 | fewer |
| Circuit3-checkpoint-lap | Safety | 41 | 49 | 37.857 | 38.000 | 0.560 | 36 | 60 | 190 | 10.888700 | 60.900 | 60.600 | 1.554 | 16 | 34 | 82 | 10.888700 | 1 | fewer |
| Synthetic-V100 | Balanced | 100 | 300 | 329.943 | 334.000 | 31.282 | 250 | 1358 | 4902 | 26.270214 | 158.914 | 166.500 | 21.324 | 82 | 420 | 1801 | 26.270214 | 1 | fewer |
| Synthetic-V500 | Balanced | 500 | 1500 | 1242.900 | 1248.500 | 22.256 | 768 | 4345 | 20179 | 29.415815 | 459.529 | 456.100 | 9.559 | 182 | 1065 | 5220 | 29.415815 | 1 | fewer |
| Synthetic-V1000 | Balanced | 1000 | 3000 | 1235.757 | 1258.400 | 64.939 | 658 | 3667 | 19421 | 23.112042 | 498.743 | 503.100 | 18.466 | 154 | 859 | 4445 | 23.112042 | 1 | fewer |
| Synthetic-V2000 | Balanced | 2000 | 6000 | 4280.343 | 4127.900 | 330.510 | 2040 | 11649 | 63058 | 29.842624 | 1911.771 | 1909.100 | 24.759 | 571 | 3275 | 18394 | 29.842624 | 1 | fewer |
| Synthetic-V5000 | Balanced | 5000 | 15000 | 12831.357 | 12722.000 | 391.613 | 4435 | 25080 | 151282 | 33.807467 | 2839.186 | 2839.600 | 53.779 | 515 | 2901 | 17840 | 33.807467 | 1 | fewer |

## Interpretation

Optimality: final costs are equal on every instance, as required when the heuristic is admissible; it is also consistent (edge costs are >= ratio * Euclidean length, so h(u) <= cost(u,v) + h(v)), so the implementation supports the consistent case and never needs to reopen closed vertices. Different presets give different scalar costs on the same ordered-checkpoint lap (the Cost columns differ by preset on every circuit) because each preset applies different weights to the same normalised terms; the lap routes themselves are almost forced by the circuit layout, whereas point-to-point routes do change with the preset (see report section on presets). Expansion counts: in this data A* expanded fewer vertices than Dijkstra in every instance (the last column), by roughly 67-88% on the synthetic graphs and about 43-62% on the circuit laps. A* is not guaranteed to expand fewer: with a weak heuristic (e.g. a preset whose distance weight is tiny, giving a near-zero ratio) or unlucky tie-breaking it can expand equal or more, but that did not occur in these instances. Fewer expansions did not always give lower wall time: in the recorded run A* was slower on all twelve circuit laps (heuristic evaluation per relaxation, and the searches are only a few hundred microseconds long) and faster on all five synthetic graphs (V=100 to V=5000); such wall-time rankings can change from run to run, so only the deterministic counters (expanded, relaxed, heap operations) are used for conclusions.

## Limitations

Timings of a few microseconds are close to timer resolution. Synthetic graphs are random geometric graphs, not city road networks. Heuristic quality depends on the preset (presets with small distance weight give a tiny ratio, hence a near-zero heuristic and Dijkstra-like behaviour).

## Conclusion

Dijkstra and A* agree on optimal cost everywhere; A*'s advantage in expansions is workload-dependent rather than guaranteed.
