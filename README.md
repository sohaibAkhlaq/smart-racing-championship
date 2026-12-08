<div align="center">

<img src="assets/ui/menu/menu_bg.png" alt="Smart Racing Championship — Street Skyline Banner" width="100%" />

# 🏎️ Smart Racing Championship — *Smart Racer Delux*

### **The Algorithmic Racing Challenge | Design and Analysis of Algorithms (CS-3001)**

[![Language: C++20](https://img.shields.io/badge/Language-C%2B%2B20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Graphics: SFML 2.6.1](https://img.shields.io/badge/Graphics-SFML%202.6.1-8CC445?style=for-the-badge&logo=sfml&logoColor=white)](third_party/SFML-2.6.1)
[![Algorithms: 12 Implemented](https://img.shields.io/badge/Algorithms-12%20Mandatory%20DAA-00D8FF?style=for-the-badge)](#the-12-mandatory-algorithms--data-structures)
[![Unit Tests: 24/24 Passed](https://img.shields.io/badge/Unit%20Tests-24%2F24%20PASSED-2EA043?style=for-the-badge)](#testing--verification)
[![Experiments: 5 Studies](https://img.shields.io/badge/Experiments-5%20Empirical%20Studies-FF9F1C?style=for-the-badge)](#five-empirical-studies--benchmark-highlights)

> **A deterministic 2D top-down algorithmic racing simulator & interactive Algorithm Lab** where every vehicle on the grid is driven live by classic graph, dynamic programming, greedy, heap, and sorting algorithms over a dynamically changing road network.

[Overview](#-overview) •
[Visual Showcase](#-game-visuals--circuits) •
[The 4 Racers](#-meet-the-4-algorithmic-racers) •
[Architecture](#-system--screen-architecture) •
[12 Algorithms](#-the-12-mandatory-algorithms--data-structures) •
[Experiments](#-five-empirical-studies--benchmark-highlights) •
[Build & Run](#-build--execution)

</div>

---

## 🎯 Overview

**Smart Racing Championship** models multi-lap motorsport circuits as weighted, partially directed, dynamically mutating graphs $G = (V, E)$ with flyover bridges, one-way counter-clockwise roundabouts, dead-end spurs, shortcuts, fuel depots, and nitro vaults.

Instead of scripted AI or machine learning, **every racer's movement, detour, pit-stop, hazard response, and championship ranking is computed in real time by handwritten C++20 algorithms**—and the **Algorithm Lab** executes and steps through the exact same production code used during live races.

> [!IMPORTANT]
> **Key Design Guarantee:** The Algorithm Lab does **not** use detached toy demos. Toggleable opt-in execution tracing (`searchTraceEnabled()`) records every frontier pick, edge relaxation, DP cell, heap operation, and sort swap directly inside the gameplay implementations.

---

## 🖼️ Game Visuals & Circuits

### Arena & Visual Atmosphere

<table>
  <tr>
    <td width="50%" align="center">
      <img src="assets/ui/intro_track.jpg" alt="Intro Racetrack Backdrop" width="100%" /><br/>
      <sub><b>Animated Intro & Hydraulic Blast-Gate Transitions</b> (<code>IntroScreen</code> + <code>Application</code>)</sub>
    </td>
    <td width="50%" align="center">
      <img src="assets/tracks/track_city.png" alt="Top-Down Circuit Arena" width="75%" /><br/>
      <sub><b>Top-Down 2D Circuit Simulation</b> — Multi-tier flyover bridges, roundabouts & progressive checkpoints</sub>
    </td>
  </tr>
</table>

### The 3 Playable Championship Circuits

Each circuit enforces **10 ordered mandatory checkpoints**, **2 risk/reward shortcuts**, **at least 1 cycle and 1 dead-end**, **fuel & nitro stations**, **one-way CCW roundabouts**, **no-immediate-U-turn physics**, and **8 deterministic timed events** loaded from JSON.

<table>
  <tr>
    <td width="33%" align="center">
      <img src="assets/ui/circuits/monza_preview.png" alt="Monza Grand Prix Ring" width="100%" />
      <h4>🏁 Circuit 01: Monza Grand Prix Ring</h4>
      <code>44 Vertices</code> • <code>54 Edges</code> • <code>8 Events</code> • <code>3 Laps</code><br/>
      <sub>High-speed outer straights, multi-tier flyover overpasses & dual roundabouts.</sub>
    </td>
    <td width="33%" align="center">
      <img src="assets/ui/circuits/canyon_preview.png" alt="Canyon Ridge Raceway" width="100%" />
      <h4>🏜️ Circuit 02: Canyon Ridge Raceway</h4>
      <code>42 Vertices</code> • <code>51 Edges</code> • <code>8 Events</code> • <code>3 Laps</code><br/>
      <sub>Technical switchbacks, blocked risk shortcuts, and steep bridge detours.</sub>
    </td>
    <td width="33%" align="center">
      <img src="assets/ui/circuits/city_preview.png" alt="Cyber City GP" width="100%" />
      <h4>🌆 Circuit 03: Cyber City GP</h4>
      <code>41 Vertices</code> • <code>49 Edges</code> • <code>8 Events</code> • <code>3 Laps</code><br/>
      <sub>Dense urban intersections with rapid road closures & live Dijkstra rerouting.</sub>
    </td>
  </tr>
</table>

---

## 🏎️ Meet the 4 Algorithmic Racers

Every race pits the human strategist against three deterministic algorithmic opponents:

| Sprite | Racer | Driving Algorithm | Strategy & Dynamic Behavior |
| :---: | :--- | :--- | :--- |
| <img src="assets/sprites/car_red.png" width="32" /> | **Player (Human)** | **Road-State Dijkstra** | Optimizes normalized multi-criteria scalar cost. Switch presets live via `[1–4]` (*Balanced, Speed, Economy, Safety*) + `[SPACE]` Nitro. |
| <img src="assets/sprites/car_blue.png" width="32" /> | **Apex Cruiser** | **Breadth-First Search (BFS)** | Minimizes edge hops (`O(V+E)`), naturally favoring long outer boulevards over multi-node roundabouts; uses fixed detours on blockages. |
| <img src="assets/sprites/car_yellow.png" width="32" /> | **Shortcut Fox** | **A\* Heuristic Search** | Uses *Speed* weights + admissible & consistent Euclidean lower bound `h(v)` and actively targets open shortcuts once per lap. |
| <img src="assets/sprites/car_green.png" width="32" /> | **Eco Optimizer** | **Dijkstra + Refueling DP** | Evaluates pit-stop detours with **Backward Refueling DP** (`RefuelDP`) to minimize total stop delay and prevent fuel DNF. |

---

## 🧭 System & Screen Architecture

### GUI Navigation Flow

```mermaid
flowchart LR
    INTRO["Intro Screen<br/>(Typewriter & Prompt)"] -->|SPACE / Click| MENU["Main Menu<br/>(Navigation & Rules Guide)"]
    MENU -->|Start Championship| RACE["Racing Screen<br/>(Live Simulation + HUD)"]
    MENU -->|Quick Race| SELECT["Circuit Select<br/>(3 Circuit Cards)"]
    SELECT -->|Launch Race| RACE
    MENU -->|Track Explorer| EXPLORE["Track Explorer<br/>(BFS / DFS / Dijkstra / A*)"]
    MENU -->|Algorithm Lab| LAB["Algorithm Lab<br/>(7 Interactive Tabs)"]
    MENU -->|Standings| CHAMP["Championship Dashboard<br/>(Merge / Quick / Heap / Top-K)"]
    RACE -->|Post-Race Classification| CHAMP
    CHAMP -->|Next Race Round| RACE
```

### Real-Time Algorithmic Gameplay Loop

```mermaid
flowchart TD
    HEAP["BinaryMinHeap Event Queue<br/>Key: (triggerTime, priority, seq)"] -->|Pop due & expiry events| GRAPH["TrackGraph (Adjacency List)<br/>ActiveEffects + Block/Open Refcounts"]
    GRAPH -->|Recompute on hazard or arrival| ROUTE["Road-State Search (edgeId, from, to)<br/>Dijkstra / A* / BFS (No-U-Turn + CCW)"]
    ROUTE --> RES["Resource Planners<br/>0/1 Knapsack DP vs Greedy | Refuel DP"]
    RES --> SIM["Kinematics, Fuel, Nitro & Checkpoints<br/>1 → 2 → ... → 10 → Start/Finish"]
    SIM -->|Race Finish| RANK["5-Tier Championship Comparator<br/>Merge Sort / 3-Way Quick Sort / Heap Sort / Top-K"]
```

<details>
<summary><b>📐 Multi-Criteria Cost Formula & Frozen Preset Weights (Click to expand)</b></summary>

All edge weights are normalized by reference medians defined in [`config/game_rules.json`](config/game_rules.json) so Dijkstra and A\* operate on strictly non-negative, finite scalar costs in [`TrackGraph::computeEffectiveEdgeCost`](src/core/TrackGraph.cpp):

$$\text{cost}(e) = w_d \cdot \frac{D(e)}{100.0} + w_t \cdot \frac{T_{\text{eff}}(e)}{2.0} + w_f \cdot \frac{F_{\text{eff}}(e)}{1.0} + w_r \cdot \frac{R_{\text{eff}}(e)}{2.0} + w_o \cdot \frac{O(e)}{4.0}$$

| Preset | Key | $w_d$ (Distance) | $w_t$ (Time) | $w_f$ (Fuel) | $w_r$ (Difficulty) | $w_o$ (Obstacle) | Strategic Role |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **Balanced** | `[1]` | `0.25` | `0.35` | `0.20` | `0.10` | `0.10` | All-round compromise across pace, burn, and safety |
| **Speed** | `[2]` | `0.10` | `0.70` | `0.05` | `0.10` | `0.05` | Maximum pace; accepts higher fuel & risk |
| **Economy** | `[3]` | `0.15` | `0.15` | `0.55` | `0.10` | `0.05` | Minimizes fuel burn & triggers earlier pit planning (`40%`) |
| **Safety** | `[4]` | `0.10` | `0.15` | `0.10` | `0.35` | `0.30` | Avoids high-difficulty roads, oil spills (`+4.0`), and caps (`+2.0`) |

</details>

---

## 🧠 The 12 Mandatory Algorithms & Data Structures

| # | Algorithm / Structure | Gameplay & Lab Role | Complexity | Source Implementation |
| :-: | :--- | :--- | :--- | :--- |
| **1** | **BFS** | Minimum-edge pathfinding (Apex Cruiser), reachability | $O(V + E)$ | [`BFS.cpp`](src/algorithms/graph/BFS.cpp) |
| **2** | **DFS** | 3-color cycle detection, components, dead-end audit, bounded alt paths | $O(V + E)$ traversal | [`DFS.cpp`](src/algorithms/graph/DFS.cpp) |
| **3** | **Dijkstra** | Optimal road-state shortest path across 4 routing presets | $O((V + E)\log V)$ | [`Dijkstra.cpp`](src/algorithms/graph/Dijkstra.cpp) |
| **4** | **A\* Search** | Admissible & consistent Euclidean lower-bound routing (Shortcut Fox) | $O((V + E)\log V)$ worst | [`AStar.cpp`](src/algorithms/graph/AStar.cpp) |
| **5** | **0/1 Knapsack DP & Refuel DP** | Optimal nitro detour selection (`O(nB)`) & pit-stop delay minimization (`O(mC^2)`) | Pseudo-poly DP | [`KnapsackDP.cpp`](src/algorithms/resources/KnapsackDP.cpp) · [`RefuelDP.cpp`](src/algorithms/resources/RefuelDP.cpp) |
| **6** | **Greedy Ratio** | Benefit-to-cost heuristic benchmarked against DP (proves suboptimality) | $O(n \log n)$ | [`GreedyPickup.cpp`](src/algorithms/resources/GreedyPickup.cpp) |
| **7** | **Backtracking** | Constraint-based procedural track synthesis with degree pruning & 3-lap validator | Exponential + pruning | [`BacktrackingGenerator.cpp`](src/algorithms/graph/BacktrackingGenerator.cpp) |
| **8** | **Prim's MST** | Undirected connected track backbone construction inside track generator | $O(E \log V)$ | [`PrimMST.cpp`](src/algorithms/graph/PrimMST.cpp) |
| **9** | **Binary Min-Heap** *(DS)* | Deterministic event queue `(time, priority, seq)`, Dijkstra/A\*/Prim & Top-K | $O(\log n)$ push/pop, $O(1)$ peek | [`BinaryMinHeap.hpp`](include/core/BinaryMinHeap.hpp) |
| **10** | **Merge Sort** | Primary **stable** championship leaderboard ranker | $O(n \log n)$, $O(n)$ space | [`MergeSort.cpp`](src/algorithms/ordering/MergeSort.cpp) |
| **11** | **Quick Sort (3-Way DNF)** | In-place Dutch National Flag partition handling duplicate ties cleanly | $O(n \log n)$ avg | [`QuickSort.cpp`](src/algorithms/ordering/QuickSort.cpp) |
| **12** | **Heap Sort + Top-K** | In-place $O(1)$-space ranker + size-$k$ min-heap podium extractor | $O(n \log n)$ / $O(n \log k)$ | [`HeapSort.cpp`](src/algorithms/ordering/HeapSort.cpp) · [`TopK.cpp`](src/algorithms/ordering/TopK.cpp) |

<details>
<summary><b>🔬 Inside the 7-Tab Algorithm Lab & Terminal Decision Audit (Click to expand)</b></summary>

1. **Tab 1 — Dijkstra vs A\*:** Compares scalar cost agreement (`PASS`), expanded nodes, relaxed edges, and heap operations—with animated frontier playback.
2. **Tab 2 — BFS vs DFS:** Contrasts hop-optimal routing against structural cycle/component/dead-end and bounded alternative-route audits.
3. **Tab 3 — 0/1 Knapsack DP vs Greedy:** Demonstrates the classic `B=10` counterexample (`A: 6/30`, `B: 5/24`, `C: 5/24` → **Greedy = 30 vs DP = 48**, gap `+18`) cell-by-cell.
4. **Tab 4 — Refuel DP:** Animates backward DP stages `dp[j][f]` and forward pit-stop purchase reconstruction (`maxPurchase = 40`, `stopDelay = 3.0s`).
5. **Tab 5 — Prim's MST:** Highlights undirected MST cut-edge selection over the active circuit graph.
6. **Tab 6 — Sorting & Top-K:** Benchmarks Merge Sort, 3-Way Quick Sort, Heap Sort, and Top-3 Min-Heap side by side.
7. **Tab 7 — Step-Through Lab:** Replays `SearchStep` traces recorded directly inside production `Dijkstra`, `A*`, `BFS`, and `DFS` with live **Deck 1 (Frontier Choices)** and **Deck 2 (Picked Order)**.

**Terminal Routing Audit:** Running via `run.bat` prints every racer's step-by-step search trace (picked vertex, cost/f-score, frontier queue snapshot, shortcut evaluations, and pit decisions) to the console upon race completion.

</details>

---

## 📊 Five Empirical Studies & Benchmark Highlights

All 5 required studies are automated in [`tests/BenchmarkRunner.cpp`](tests/BenchmarkRunner.cpp) (2 warm-up + 7 timed runs per data point, `/O2` Release build, excluding I/O and rendering). Raw CSVs live in [`results/raw/`](results/raw) and full interpretations live in [`results/summaries/`](results/summaries).

| Study | Scope & Dataset | Key Empirical Finding | Raw & Summary Files |
| :---: | :--- | :--- | :--- |
| **Exp 1** | **BFS & DFS** (`V = 200..20,000`, sparse `E=2V` & dense `E=8V`) | Both visit `V` nodes and examine `2E` adjacency entries; normalized `us/(V+E)` stays bounded (`~0.045–0.29 us`), confirming linear $O(V+E)$ scaling. | [`exp1_bfs_dfs.csv`](results/raw/exp1_bfs_dfs.csv) · [`Summary`](results/summaries/exp1_summary.md) |
| **Exp 2** | **Dijkstra vs A\*** (All 3 circuits × 4 presets + synthetic `V=100..5,000`) | **100% optimal cost match** everywhere; A\* reduces expanded nodes by **43–62%** on circuits and **67–88%** on synthetic graphs (`V=5000`: `515` vs `4435`). | [`exp2_dijkstra_astar.csv`](results/raw/exp2_dijkstra_astar.csv) · [`Summary`](results/summaries/exp2_summary.md) |
| **Exp 3** | **Knapsack DP vs Greedy** (Supplied + 3 team cases + random `n=8..400`) | DP matches `2^n` exhaustive search on all `n<=20`; Greedy strictly suboptimal on all 4 crafted cases (e.g., `30 vs 48`, `160 vs 220`, `11 vs 16`). | [`exp3_dp_greedy.csv`](results/raw/exp3_dp_greedy.csv) · [`Summary`](results/summaries/exp3_summary.md) |
| **Exp 4** | **Event Min-Heap** (`n=100..100,000`, ties, 25% cancellations, expiries) | Exact `(triggerTime, priority, insertionSequence)` match vs `std::sort`; lazy deletion cleanly discards all cancelled events at pop time. | [`exp4_event_queue.csv`](results/raw/exp4_event_queue.csv) · [`Summary`](results/summaries/exp4_summary.md) |
| **Exp 5** | **Merge / Quick / Heap Sort & Top-K** (`n=100..50,000`, 5 input patterns) | All 3 sorts + Top-K agree 100% on the 5-tier comparator; Merge uses fewest comparisons; Top-K beats full sort when $k \ll n$ (`9.0 ms` vs `18.9 ms` at `n=50k, k<=10`). | [`exp5_sorting_patterns.csv`](results/raw/exp5_sorting_patterns.csv) · [`Summary`](results/summaries/exp5_summary.md) |

---

## ✅ Testing & Verification

Run `UnitTests.exe` (or `run_tests.bat`) to execute **24 automated audit suites** in [`tests/UnitTests.cpp`](tests/UnitTests.cpp):
- **Graph & Data Validation:** Duplicate vertex/edge rejection, non-finite coordinate guards, disconnected/cyclic/dead-end/directed topologies.
- **Exhaustive Routing Parity:** **21,016** preset/pair checks verifying `Dijkstra == A*` and **5,254** `BFS` pair checks across all 3 circuits.
- **Realistic Driving Integration:** **2,992** racer arrivals checked across 3 circuits × 4 presets (`0` mid-road U-turns, overlapping closures, recovery waiting, 10-checkpoint progression).
- **Resource & Ordering Audits:** DP vs exhaustive search, RefuelDP edge cases, lazy cancellation & overlapping temporary expiries, Merge Sort stability, and 5-tier tie-breaking.

---

## 🛠️ Build & Execution

### Prerequisites
- **OS:** Windows 10 / 11 (x64)
- **Compiler:** MSVC with C++20 support (Visual Studio 2022/2026 Build Tools)
- **Dependencies:** SFML 2.6.1 headers, libs, and OpenAL DLLs are **already bundled** in [`third_party/SFML-2.6.1/`](third_party/SFML-2.6.1) and [`bin/`](bin).

### Quick Start

```bat
:: 1. Build SmartRacing.exe, UnitTests.exe, and BenchmarkRunner.exe (Release /O2)
compile.bat

:: 2. Launch the GUI Game (adds bin\ DLLs to PATH automatically)
run.bat

:: 3. Run the 24-suite Unit Test Verification
run_tests.bat

:: 4. Re-generate all 5 Empirical Experiment CSVs & Markdown Summaries
BenchmarkRunner.exe
```

### Controls

| Context | Input | Action |
| :--- | :---: | :--- |
| **Racing** | `1` `2` `3` `4` | Switch Dijkstra routing preset live (*Balanced / Speed / Economy / Safety*) |
| **Racing** | `SPACE` | Activate Nitro Boost (`1.5x` speed, `2x` fuel burn for `4.0s`) |
| **Racing** | `P` / `R` / `ESC` | Pause/Resume • Restart Race • Return to Main Menu |
| **Track Explorer** | `Left-Click` / `1–4` | Select Checkpoint `1–10` on map • Switch Preset • Run/Pause Path Animation |
| **Algorithm Lab** | `1–7` / `V` / `T` | Switch Tabs `1–7` • Toggle Step Animation • Cycle Circuit (`[ ]` changes target) |
| **Step-Through Tab** | `D` `A` `B` `F` / `SPACE` / `P` | Select Dijkstra / A\* / BFS / DFS • Advance 1 Step • Auto-Play |

---

## 📁 Project Structure

```text
smart-racing-championship/
├── assets/                  # Sprites, track textures, bridge decks, UI icons, fonts & audio
├── bin/                     # Pre-bundled SFML 2.6.1 & OpenAL runtime DLLs
├── config/
│   ├── circuits/            # track1_monza.json, track2_canyon.json, track3_city.json
│   ├── events/              # events_track1.json .. events_track3.json
│   └── game_rules.json      # Frozen rules, fuel scale & normalization constants
├── docs/
│   └── Technical_Report.pdf # Complete DAA Technical Report
├── include/ & src/
│   ├── algorithms/          # graph/ (BFS, DFS, Dijkstra, A*, PrimMST, BacktrackingGenerator)
│   │                        # resources/ (KnapsackDP, GreedyPickup, RefuelDP)
│   │                        # ordering/ (MergeSort, QuickSort, HeapSort, TopK)
│   ├── core/                # TrackGraph, BinaryMinHeap, CircuitLoader, RaceEngine, Types
│   └── screens/             # Intro, MainMenu, CircuitSelect, TrackExplorer, Racing, Lab, Championship
├── results/                 # Raw CSV measurements & markdown experiment summaries
├── tests/                   # UnitTests.cpp (24 suites) & BenchmarkRunner.cpp (5 studies)
├── CMakeLists.txt           # CMake build definition
├── compile.bat / run.bat    # One-click Windows MSVC build & launch scripts
```

---

## 👥 Team & Acknowledgements

Developed for **CS-3001: Design and Analysis of Algorithms (Section SE-C)** — FAST-NUCES:

| Member | Registration ID |
| :--- | :---: |
| **Shaiman Qasir** | `24I-3074` |
| **Sohaib Akhlaq** | `24I-3108` |
| **Muhammad Hassam** | `24I-3107` |

**Third-Party Libraries:** [SFML 2.6.1](https://www.sfml-dev.org/) (Simple and Fast Multimedia Library) & OpenAL Soft for 2D rendering and audio playback. All core graph, DP, greedy, heap, backtracking, and sorting algorithms are written from scratch in C++20.
