#include "screens/Application.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace src {

namespace {
    constexpr double kGateCloseDur = 0.62;
    constexpr double kGateHoldDur  = 0.22;
    constexpr double kGateOpenDur  = 0.62;

    // Slow hydraulic start -> fast mid-stroke surge -> slow cushioned lock
    double easeInOutQuart(double t) {
        t = std::clamp(t, 0.0, 1.0);
        return (t < 0.5) ? (8.0 * t * t * t * t) : (1.0 - std::pow(-2.0 * t + 2.0, 4) * 0.5);
    }

    double smoothstep01(double t) {
        t = std::clamp(t, 0.0, 1.0);
        return t * t * (3.0 - 2.0 * t);
    }
} // namespace

Application::Application()
    : window_(sf::VideoMode(1280, 720), "Smart Racer Delux - DAA Algorithmic Challenge", sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);

    // Initialize renderer and preloaded zero-latency audio (looped BGM + click SFX)
    RenderUtils::instance().init();
    AudioManager::instance().init();

    introScreen_ = std::make_unique<IntroScreen>();
    mainMenuScreen_ = std::make_unique<MainMenuScreen>();
    circuitSelectScreen_ = std::make_unique<CircuitSelectScreen>();
    trackExplorerScreen_ = std::make_unique<TrackExplorerScreen>();
    racingScreen_ = std::make_unique<RacingScreen>();
    algorithmLabScreen_ = std::make_unique<AlgorithmLabScreen>();
    championshipScreen_ = std::make_unique<ChampionshipScreen>();
}

Screen* Application::getCurrentScreen() {
    switch (currentScreenType_) {
        case ScreenType::Intro: return introScreen_.get();
        case ScreenType::MainMenu: return mainMenuScreen_.get();
        case ScreenType::CircuitSelect: return circuitSelectScreen_.get();
        case ScreenType::TrackExplorer: return trackExplorerScreen_.get();
        case ScreenType::Racing: return racingScreen_.get();
        case ScreenType::AlgorithmLab: return algorithmLabScreen_.get();
        case ScreenType::Championship: return championshipScreen_.get();
        default: return mainMenuScreen_.get();
    }
}

void Application::transitionTo(ScreenType next) {
    if (next == ScreenType::None) return;

    if (next == ScreenType::Intro) {
        introScreen_->resetAnimation();
    } else if (currentScreenType_ == ScreenType::MainMenu && next == ScreenType::CircuitSelect) {
        circuitSelectScreen_->setSelectedCircuitIndex(mainMenuScreen_->getSelectedTrackIndex());
    } else if (currentScreenType_ == ScreenType::CircuitSelect && next == ScreenType::Racing) {
        int trackIdx = circuitSelectScreen_->getSelectedCircuitIndex();
        championshipScreen_->startChampionship(trackIdx, false);
        racingScreen_->setupRace(trackIdx, false, 3);
    } else if (currentScreenType_ == ScreenType::MainMenu && next == ScreenType::Racing) {
        bool champ = mainMenuScreen_->isChampionshipMode();
        int trackIdx = mainMenuScreen_->getSelectedTrackIndex();
        championshipScreen_->startChampionship(trackIdx, champ);
        racingScreen_->setupRace(trackIdx, champ, 3);
    } else if (currentScreenType_ == ScreenType::Racing && next == ScreenType::Championship) {
        championshipScreen_->updateStandings(racingScreen_->getLatestResults(), racingScreen_->getRaceSerial());
    } else if (currentScreenType_ == ScreenType::Championship && next == ScreenType::Racing) {
        int nextTrack = championshipScreen_->getNextCircuitIndex();
        racingScreen_->setupRace(nextTrack, true, 3);
    }

    currentScreenType_ = next;
}

void Application::updateGateTransition(double dt) {
    if (gatePhase_ == GatePhase::Idle) return;

    gateTimer_ += dt;
    if (gatePhase_ == GatePhase::Closing && gateTimer_ >= kGateCloseDur) {
        // Gates have locked shut over pitch black: perform the screen swap & race setup cleanly behind closed doors
        gatePhase_ = GatePhase::Hold;
        gateTimer_ = 0.0;
        transitionTo(pendingScreenType_);
        pendingScreenType_ = ScreenType::None;
    } else if (gatePhase_ == GatePhase::Hold && gateTimer_ >= kGateHoldDur) {
        gatePhase_ = GatePhase::Opening;
        gateTimer_ = 0.0;
    } else if (gatePhase_ == GatePhase::Opening && gateTimer_ >= kGateOpenDur) {
        gatePhase_ = GatePhase::Idle;
        gateTimer_ = 0.0;
    }
}

void Application::renderGateTransition(sf::RenderTarget& target) const {
    drawGateOverlay(target, gatePhase_, gateTimer_);
}

void Application::drawGateOverlay(sf::RenderTarget& target, GatePhase gatePhase, double gateTimer) {
    if (gatePhase == GatePhase::Idle) return;

    auto& ru = RenderUtils::instance();
    const sf::Texture* leftTex  = ru.getTexture("gate_left");
    const sf::Texture* rightTex = ru.getTexture("gate_right");

    float closedFrac = 1.0f;
    if (gatePhase == GatePhase::Closing) {
        double u = std::clamp(gateTimer / kGateCloseDur, 0.0, 1.0);
        closedFrac = static_cast<float>(easeInOutQuart(u));
    } else if (gatePhase == GatePhase::Hold) {
        closedFrac = 1.0f;
    } else if (gatePhase == GatePhase::Opening) {
        double u = std::clamp(gateTimer / kGateOpenDur, 0.0, 1.0);
        closedFrac = static_cast<float>(1.0 - easeInOutQuart(u));
    }

    // Pitch black transition backdrop: fades cleanly to solid opaque #000000 as the gates lock together
    const double blackRamp = smoothstep01((static_cast<double>(closedFrac) - 0.12) / 0.72);
    sf::RectangleShape pitchBlackBg(sf::Vector2f(1280.0f, 720.0f));
    pitchBlackBg.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(255.0 * blackRamp)));
    target.draw(pitchBlackBg);

    // Flush zero-overlap gate coordinates: 720x720 sprites meet strictly tip-to-tip (ov = 4px) without coming over one another
    constexpr float gateW = 720.0f;
    constexpr float ov    = 4.0f;
    constexpr float leftOpenX    = -gateW - 8.0f;
    constexpr float rightOpenX   = 1280.0f + 8.0f;
    constexpr float leftClosedX  = 640.0f - gateW + ov * 0.5f; // -78.0f
    constexpr float rightClosedX = 640.0f - ov * 0.5f;         // +638.0f

    const float leftX  = leftOpenX  + (leftClosedX  - leftOpenX)  * closedFrac;
    const float rightX = rightOpenX + (rightClosedX - rightOpenX) * closedFrac;

    if (leftTex && rightTex) {
        sf::Sprite spL(*leftTex);
        spL.setScale(gateW / static_cast<float>(leftTex->getSize().x),
                     720.0f / static_cast<float>(leftTex->getSize().y));
        spL.setPosition(leftX, 0.0f);
        target.draw(spL);

        sf::Sprite spR(*rightTex);
        spR.setScale(gateW / static_cast<float>(rightTex->getSize().x),
                     720.0f / static_cast<float>(rightTex->getSize().y));
        spR.setPosition(rightX, 0.0f);
        target.draw(spR);
    } else {
        sf::RectangleShape pL(sf::Vector2f(gateW, 720.0f));
        pL.setPosition(leftX, 0.0f);
        pL.setFillColor(sf::Color(24, 28, 36));
        target.draw(pL);
        sf::RectangleShape pR(sf::Vector2f(gateW, 720.0f));
        pR.setPosition(rightX, 0.0f);
        pR.setFillColor(sf::Color(24, 28, 36));
        target.draw(pR);
    }
}

void Application::run() {
    sf::Clock clock;

    while (window_.isOpen()) {
        sf::Time elapsed = clock.restart();
        double dt = std::min(static_cast<double>(elapsed.asSeconds()), 0.05);

        Screen* current = getCurrentScreen();

        sf::Event event;
        while (window_.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window_.close();
            }
            if (gatePhase_ == GatePhase::Idle && current) {
                current->handleEvent(event);
            }
        }

        if (gatePhase_ == GatePhase::Idle && current) {
            ScreenType next = current->getNextScreen();
            if (next == ScreenType::Exit) {
                window_.close();
                break;
            } else if (next != ScreenType::None) {
                current->clearNextScreen();
                pendingScreenType_ = next;
                gatePhase_ = GatePhase::Closing;
                gateTimer_ = 0.0;
            } else {
                current->update(dt);
            }
        } else {
            updateGateTransition(dt);
            current = getCurrentScreen();
            // Do NOT advance RacingScreen simulation until gates have completely opened and disappeared
            if (gatePhase_ == GatePhase::Opening && current && currentScreenType_ != ScreenType::Racing) {
                current->update(dt);
            }
        }

        window_.clear();
        if (current) {
            current->render(window_);
        }
        renderGateTransition(window_);
        window_.display();
    }

    AudioManager::instance().shutdown();
}

} // namespace src
