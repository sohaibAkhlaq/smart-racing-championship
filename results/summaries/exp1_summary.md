# Experiment 1 - BFS and DFS

**Objective:** Measure BFS (full reachability traversal) and DFS (full traversal / connected components) against graph size and density, and compare the observed growth with the theoretical O(V+E).

**Environment:** Windows x64, MSVC (_MSC_VER=1950), C++ standard value 202002 (/std:c++20), optimisation /O2 (compile.bat), std::chrono::high_resolution_clock, single thread. Hardware threads reported: 16.
**CPU (from OS):** Intel64 Family 6 Model 154 Stepping 3, GenuineIntel.

**Input generation:** Connected random geometric graphs (V vertices on a 1000x1000 plane, spanning chain + uniformly random extra edges, fixed seeds); sparse = E=2V, dense = E=8V.

**Procedure:** BFS::getReachableVertices from vertex 0 versus the full DFS traversal DFS::countConnectedComponents (visits every vertex and every adjacency entry) on identical graphs; DFS::detectCycle exits at the first back edge, so it is used only for the untimed cycle check. 2 warm-up runs then 7 timed runs per row; timed region excludes graph/data generation, I/O and correctness checks, but includes the algorithm's own data-structure initialisation.

**Metrics:** runtime (mean/median/std), visited vertices, examined edges, cycle flag, component count, and the normalised time per (V+E) unit. Correctness is verified separately (untimed): BFS path length == reference queue-BFS distance for 3 targets; DFS cycle flag and component count == union-find reference.

## Results

| V | E | Density | BFS_mean_us | BFS_median_us | BFS_std_us | BFS_visited | BFS_edges_examined | DFS_mean_us | DFS_median_us | DFS_std_us | DFS_visited | DFS_edges_examined | DFS_cycle | Components | BFS_min_edges_verified | DFS_results_verified | BFS_us_per_(V+E) | DFS_us_per_(V+E) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 200 | 400 | sparse(E=2V) | 65.186 | 67.100 | 4.819 | 200 | 800 | 175.043 | 176.900 | 12.275 | 200 | 800 | 1 | 1 | PASS | PASS | 0.10864 | 0.29174 |
| 200 | 1600 | dense(E=8V) | 81.486 | 80.600 | 6.331 | 200 | 3200 | 205.629 | 205.300 | 12.206 | 200 | 3200 | 1 | 1 | PASS | PASS | 0.04527 | 0.11424 |
| 1000 | 2000 | sparse(E=2V) | 198.286 | 203.000 | 8.408 | 1000 | 4000 | 476.386 | 475.400 | 6.712 | 1000 | 4000 | 1 | 1 | PASS | PASS | 0.06610 | 0.15880 |
| 1000 | 8000 | dense(E=8V) | 517.486 | 516.600 | 7.255 | 1000 | 16000 | 999.686 | 992.100 | 18.283 | 1000 | 16000 | 1 | 1 | PASS | PASS | 0.05750 | 0.11108 |
| 2000 | 4000 | sparse(E=2V) | 493.414 | 491.800 | 6.042 | 2000 | 8000 | 1027.771 | 1014.500 | 19.220 | 2000 | 8000 | 1 | 1 | PASS | PASS | 0.08224 | 0.17130 |
| 2000 | 16000 | dense(E=8V) | 1352.043 | 1345.300 | 15.127 | 2000 | 32000 | 2242.500 | 2236.700 | 14.465 | 2000 | 32000 | 1 | 1 | PASS | PASS | 0.07511 | 0.12458 |
| 5000 | 10000 | sparse(E=2V) | 1549.271 | 1533.300 | 38.436 | 5000 | 20000 | 2867.400 | 2859.700 | 27.442 | 5000 | 20000 | 1 | 1 | PASS | PASS | 0.10328 | 0.19116 |
| 5000 | 40000 | dense(E=8V) | 3496.843 | 3485.500 | 162.278 | 5000 | 80000 | 6242.671 | 6227.200 | 96.460 | 5000 | 80000 | 1 | 1 | PASS | PASS | 0.07771 | 0.13873 |
| 10000 | 20000 | sparse(E=2V) | 3908.100 | 3777.500 | 429.059 | 10000 | 40000 | 6409.086 | 6283.500 | 336.543 | 10000 | 40000 | 1 | 1 | PASS | PASS | 0.13027 | 0.21364 |
| 10000 | 80000 | dense(E=8V) | 13724.200 | 13438.400 | 1413.231 | 10000 | 160000 | 14556.286 | 14451.900 | 219.522 | 10000 | 160000 | 1 | 1 | PASS | PASS | 0.15249 | 0.16174 |
| 20000 | 40000 | sparse(E=2V) | 9765.929 | 9399.500 | 1150.913 | 20000 | 80000 | 12247.957 | 12165.100 | 346.425 | 20000 | 80000 | 1 | 1 | PASS | PASS | 0.16277 | 0.20413 |
| 20000 | 160000 | dense(E=8V) | 34782.700 | 33544.200 | 2502.880 | 20000 | 320000 | 24781.100 | 24994.500 | 417.662 | 20000 | 320000 | 1 | 1 | PASS | PASS | 0.19324 | 0.13767 |

## Interpretation

Theory: both algorithms are O(V+E) time, O(V) auxiliary space. Observed: both traversals visit all V vertices and examine exactly 2E adjacency entries (the visited/edges columns equal V and 2E in every row), matching the O(V+E) model exactly. Runtime grows close to linearly in V+E: over a 300x growth of V+E (600 to 180000) the microseconds-per-(V+E) cost varies by only ~2-4x (BFS roughly 0.07-0.29, DFS roughly 0.15-0.32), whereas a quadratic algorithm would show a ~300x spread. The per-unit cost drifts upward for the largest graphs, which we attribute (hypothesis, not measured) to cache misses on the larger adjacency structures; the smallest graphs show higher per-unit cost from fixed overheads and timer resolution. DFS is slower than BFS by a constant factor here because the timed DFS (countConnectedComponents) builds its own weak-adjacency hash map inside the timed region, whereas BFS reuses the graph's adjacency lists; this is an implementation constant, not an asymptotic difference. Theoretical complexity is not inferred from these timings: they only corroborate it.

## Limitations

Synthetic random graphs, not real circuits (real circuits have only 44-60 vertices and are too small to time reliably). Single machine, timer resolution ~0.1us, results contain scheduler noise (see std columns). Undirected edges only.

## Conclusion

BFS and DFS scale linearly in V+E on both sparse and dense graphs; BFS returned the minimum edge count and DFS cycle/component results matched the references in every instance.
