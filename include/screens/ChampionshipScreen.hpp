#pragma once

#include "screens/Screen.hpp"
#include "core/Types.hpp"
#include <vector>

namespace src {

class ChampionshipScreen : public Screen {
public:
    ChampionshipScreen();

    // Begin a fresh championship (or a single Quick Race): zero standings, race counter reset.
    void startChampionship(int firstCircuitIndex, bool championshipMode);
    // Apply one finished race. raceSerial identifies the race so re-opening the screen never double-counts.
    void updateStandings(const std::vector<RaceResult>& raceResults, int raceSerial);
    bool isChampionshipComplete() const { return racesCompleted_ >= totalRaces_; }

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

    int getNextCircuitIndex() const { return (firstCircuit_ + racesCompleted_) % kCircuitCount; }

private:
    ScreenType nextScreen_{ScreenType::None};
    static constexpr int kCircuitCount = 3;
    int firstCircuit_{0};
    int racesCompleted_{0};
    int totalRaces_{kCircuitCount};
    bool championshipMode_{true};
    int lastRecordedSerial_{-1};

    std::vector<ChampionshipEntry> standings_;
    std::string sortingAlgorithm_{"MERGE_SORT"};
    int topKValue_{10}; // 3, 5, 10
    AlgorithmStats lastSortStats_;

    sf::Vector2i mousePos_;

    void sortStandings();
};

} // namespace src
