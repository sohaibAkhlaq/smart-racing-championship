cmake_minimum_required(VERSION 3.20)
project(SmartRacingChampionship CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)
include_directories(third_party/SFML-2.6.1/include)
link_directories(third_party/SFML-2.6.1/lib)

set(CORE_SOURCES
    src/core/TrackGraph.cpp
    src/core/CircuitLoader.cpp
    src/core/RaceEngine.cpp
    src/algorithms/graph/BFS.cpp
    src/algorithms/graph/DFS.cpp
    src/algorithms/graph/Dijkstra.cpp
    src/algorithms/graph/AStar.cpp
    src/algorithms/graph/PrimMST.cpp
    src/algorithms/graph/BacktrackingGenerator.cpp
    src/algorithms/resources/KnapsackDP.cpp
    src/algorithms/resources/RefuelDP.cpp
    src/algorithms/resources/GreedyPickup.cpp
    src/algorithms/ordering/MergeSort.cpp
    src/algorithms/ordering/QuickSort.cpp
    src/algorithms/ordering/HeapSort.cpp
    src/algorithms/ordering/TopK.cpp
)

set(GUI_SOURCES
    src/screens/RenderUtils.cpp
    src/screens/AudioManager.cpp
    src/screens/IntroScreen.cpp
    src/screens/MainMenuScreen.cpp
    src/screens/CircuitSelectScreen.cpp
    src/screens/TrackExplorerScreen.cpp
    src/screens/RacingScreen.cpp
    src/screens/AlgorithmLabScreen.cpp
    src/screens/ChampionshipScreen.cpp
    src/screens/Application.cpp
    src/main.cpp
)

# Main Game Executable
add_executable(SmartRacing ${CORE_SOURCES} ${GUI_SOURCES})
target_link_libraries(SmartRacing sfml-graphics sfml-window sfml-system sfml-audio)

# Unit Tests Executable
add_executable(UnitTests tests/UnitTests.cpp ${CORE_SOURCES})

# Benchmark Runner Executable
add_executable(BenchmarkRunner tests/BenchmarkRunner.cpp ${CORE_SOURCES})
