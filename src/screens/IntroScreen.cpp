#include "screens/IntroScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace src {

namespace {
    const sf::FloatRect kPromptBounds(415.0f, 632.0f, 450.0f, 48.0f);

    float easeOutCubicF(float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }

    float easeInOutCubicF(float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return (t < 0.5f) ? (4.0f * t * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
    }

    sf::Color withAlpha(sf::Color c, float aFrac) {
        aFrac = std::clamp(aFrac, 0.0f, 1.0f);
        c.a = static_cast<sf::Uint8>(static_cast<float>(c.a) * aFrac);
        return c;
    }

    // Smooth character-by-character typewriter reveal centered symmetrically at (cx, cy)
    void drawTypewriterNameReveal(sf::RenderTarget& target, const sf::Font& font,
                                  const std::string& fullText, unsigned int size,
                                  float cx, float cy, sf::Color col, sf::Color caretCol,
                                  double animTime, float startT, float duration, float globalFade) {
        double elapsed = animTime - static_cast<double>(startT);
        if (elapsed <= 0.0) return;

        sf::Text fullMeasure(fullText, font, size);
        fullMeasure.setStyle(sf::Text::Bold);
        sf::FloatRect fb = fullMeasure.getLocalBounds();
        const float anchorX = cx - fb.width * 0.5f - fb.left;
        const float anchorY = cy - fb.height * 0.5f - fb.top;

        double norm = std::clamp(elapsed / std::max(0.05, static_cast<double>(duration)), 0.0, 1.0);
        const size_t totalChars = fullText.size();
        const size_t charCount = std::min(totalChars, static_cast<size_t>(std::floor(norm * static_cast<double>(totalChars) + 0.001)));

        if (charCount > 0) {
            std::string sub = fullText.substr(0, charCount);

            // Soft 3D offset drop shadow matching MainMenu / Overlay typography
            sf::Text sh2(sub, font, size);
            sh2.setStyle(sf::Text::Bold);
            sh2.setPosition(anchorX + 2.5f, anchorY + 2.5f);
            sh2.setFillColor(withAlpha(sf::Color(0, 0, 0, 240), globalFade));
            target.draw(sh2);

            sf::Text sh1(sub, font, size);
            sh1.setStyle(sf::Text::Bold);
            sh1.setPosition(anchorX + 1.0f, anchorY + 1.0f);
            sh1.setFillColor(withAlpha(sf::Color(8, 36, 68, 220), globalFade));
            target.draw(sh1);

            sf::Text mainT(sub, font, size);
            mainT.setStyle(sf::Text::Bold);
            mainT.setPosition(anchorX, anchorY);
            mainT.setFillColor(withAlpha(col, globalFade));
            target.draw(mainT);

            if (norm < 1.0) {
                sf::Vector2f caretPos = mainT.findCharacterPos(charCount);
                float caretBlink = 0.65f + 0.35f * std::sin(static_cast<float>(animTime) * 18.0f);

                sf::RectangleShape glow(sf::Vector2f(8.0f, static_cast<float>(size) * 0.95f));
                glow.setPosition(caretPos.x - 1.5f, cy - static_cast<float>(size) * 0.45f);
                glow.setFillColor(withAlpha(caretCol, 0.35f * caretBlink * globalFade));
                target.draw(glow);

                sf::RectangleShape caret(sf::Vector2f(3.0f, static_cast<float>(size) * 0.92f));
                caret.setPosition(caretPos.x + 1.0f, cy - static_cast<float>(size) * 0.44f);
                caret.setFillColor(withAlpha(sf::Color::White, caretBlink * globalFade));
                target.draw(caret);
            }
        } else if (norm < 1.0) {
            sf::RectangleShape caret(sf::Vector2f(3.0f, static_cast<float>(size) * 0.92f));
            caret.setPosition(cx - fb.width * 0.5f, cy - static_cast<float>(size) * 0.44f);
            caret.setFillColor(withAlpha(caretCol, globalFade));
            target.draw(caret);
        }
    }

    void drawCenteredArcadeHeading(sf::RenderTarget& target, const sf::Font& font,
                                   const std::string& text, unsigned int size,
                                   float cx, float cy, sf::Color fillCol, sf::Color shadowCol,
                                   float alphaFrac, float slideY = 0.0f) {
        if (alphaFrac <= 0.005f) return;

        sf::Text t(text, font, size);
        t.setStyle(sf::Text::Bold);
        sf::FloatRect b = t.getLocalBounds();
        float tx = cx - b.width * 0.5f - b.left;
        float ty = cy + slideY - b.height * 0.5f - b.top;

        // Heavy black base shadow
        t.setPosition(tx + 3.0f, ty + 3.0f);
        t.setFillColor(withAlpha(sf::Color(0, 0, 0, 240), alphaFrac));
        target.draw(t);

        // Chromatic accent mid-shadow
        t.setPosition(tx + 1.4f, ty + 1.4f);
        t.setFillColor(withAlpha(shadowCol, alphaFrac));
        target.draw(t);

        // Foreground headline
        t.setPosition(tx, ty);
        t.setFillColor(withAlpha(fillCol, alphaFrac));
        target.draw(t);
    }

    void drawExpandingRule(sf::RenderTarget& target, float cx, float y, float fullW, float thickness,
                           sf::Color col, float prog) {
        float p = easeInOutCubicF(prog);
        if (p <= 0.005f) return;
        float w = fullW * p;
        sf::RectangleShape bar(sf::Vector2f(w, thickness));
        bar.setPosition(cx - w * 0.5f, y);
        bar.setFillColor(withAlpha(col, std::min(1.0f, p * 1.4f)));
        target.draw(bar);
    }
} // namespace

void IntroScreen::resetAnimation() {
    animTime_ = 0.0;
    nextScreen_ = ScreenType::None;
}

void IntroScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Return) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
        if (kPromptBounds.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
        }
    }
}

void IntroScreen::update(double dt) {
    animTime_ += dt;
}

void IntroScreen::drawSpacePrompt(sf::RenderTarget& target, const std::string& label, sf::Color accentCol, float alphaFrac) {
    float vis = easeOutCubicF(alphaFrac);
    if (vis <= 0.01f) return;

    auto& ru = RenderUtils::instance();
    const float t = static_cast<float>(animTime_);
    const float pulse = 0.55f + 0.45f * std::sin(t * 3.8f);
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
    const bool hovered = kPromptBounds.contains(mPos);

    // Subtle outer glow aura matching app button palette
    sf::ConvexShape aura = RenderUtils::createRoundedRect(
        kPromptBounds.left - 3.0f, kPromptBounds.top - 3.0f,
        kPromptBounds.width + 6.0f, kPromptBounds.height + 6.0f, 10.0f);
    aura.setFillColor(withAlpha(hovered ? sf::Color(255, 215, 65, 55) : sf::Color(0, 200, 255, static_cast<sf::Uint8>(20 + 26 * pulse)), vis));
    target.draw(aura);

    // Beveled obsidian button capsule
    sf::ConvexShape pill = RenderUtils::createRoundedRect(
        kPromptBounds.left, kPromptBounds.top,
        kPromptBounds.width, kPromptBounds.height, 8.0f);
    pill.setFillColor(withAlpha(hovered ? sf::Color(18, 36, 62) : sf::Color(8, 14, 24), vis * 0.94f));
    pill.setOutlineColor(withAlpha(hovered ? sf::Color(255, 225, 85) : accentCol, vis * (0.55f + 0.45f * pulse)));
    pill.setOutlineThickness(hovered ? 2.0f : 1.6f);
    target.draw(pill);

    // Top specular glass sheen
    sf::RectangleShape gloss(sf::Vector2f(kPromptBounds.width - 24.0f, 1.2f));
    gloss.setPosition(kPromptBounds.left + 12.0f, kPromptBounds.top + 1.8f);
    gloss.setFillColor(withAlpha(hovered ? sf::Color(255, 240, 160, 190) : sf::Color(140, 225, 255, 110), vis));
    target.draw(gloss);

    // Action label rendered in signature app Arcade Classic font
    const sf::Color txtCol = hovered
        ? sf::Color(255, 232, 95)
        : sf::Color(225 + static_cast<sf::Uint8>(30 * pulse), 240 + static_cast<sf::Uint8>(15 * pulse), 255);

    sf::Text pt(label, ru.getArcadeFont(), 20);
    pt.setStyle(sf::Text::Bold);
    sf::FloatRect tb = pt.getLocalBounds();
    const float cx = kPromptBounds.left + kPromptBounds.width * 0.5f;
    const float cy = kPromptBounds.top + kPromptBounds.height * 0.5f;
    const float tx = cx - tb.width * 0.5f - tb.left;
    const float ty = cy - tb.height * 0.5f - tb.top - 1.0f;

    pt.setPosition(tx + 2.0f, ty + 2.0f);
    pt.setFillColor(withAlpha(sf::Color(0, 0, 0, 235), vis));
    target.draw(pt);

    pt.setPosition(tx, ty);
    pt.setFillColor(withAlpha(txtCol, vis));
    target.draw(pt);
}

void IntroScreen::render(sf::RenderTarget& target) {
    target.clear(sf::Color::Black);

    auto& ru = RenderUtils::instance();
    const float t = static_cast<float>(animTime_);
    const float fade = easeOutCubicF(t / 0.55f);

    const sf::Color cyanAccent(0, 220, 255);
    const sf::Color goldAccent(255, 215, 65);
    const sf::Color whiteCol(245, 250, 255);

    // 1. Perspective Racetrack Backdrop (assets/ui/intro_track.jpg)
    if (const sf::Texture* track = ru.getTexture("intro_track")) {
        sf::Sprite background(*track);
        const auto size = track->getSize();
        background.setScale(1280.0f / static_cast<float>(size.x), 720.0f / static_cast<float>(size.y));
        background.setColor(withAlpha(sf::Color::White, fade));
        target.draw(background);
    }

    // Subtle horizon spotlight pool blending black sky cleanly into the track vanishing point
    for (int i = 3; i >= 1; --i) {
        float rad = 95.0f + static_cast<float>(i) * 75.0f;
        sf::CircleShape glow(rad);
        glow.setOrigin(rad, rad);
        glow.setScale(1.8f, 0.45f);
        glow.setPosition(640.0f, 295.0f);
        glow.setFillColor(sf::Color(0, 110, 175, static_cast<sf::Uint8>((14 - i * 3) * fade)));
        target.draw(glow);
    }

    // 2. Upper Horizon Game Title & Subtitle Stack (Y: 64..285 cleanly above the track horizon)
    const float titleReveal = easeOutCubicF((t - 0.08f) / 0.55f);
    const float slideUp = (1.0f - titleReveal) * 14.0f;

    sf::Text topTag("DESIGN & ANALYSIS OF ALGORITHMS  |  2026", ru.getMonoFont(), 11);
    topTag.setStyle(sf::Text::Bold);
    sf::FloatRect ttb = topTag.getLocalBounds();
    topTag.setOrigin(ttb.left + ttb.width * 0.5f, ttb.top + ttb.height * 0.5f);
    topTag.setPosition(640.0f, 76.0f + slideUp * 0.6f);
    topTag.setFillColor(withAlpha(cyanAccent, titleReveal * 0.92f));
    target.draw(topTag);

    drawCenteredArcadeHeading(target, ru.getArcadeFont(), "SMART RACER", 62,
                              640.0f, 132.0f, whiteCol, sf::Color(0, 110, 175, 210),
                              titleReveal, slideUp);

    drawCenteredArcadeHeading(target, ru.getArcadeFont(), "DELUX", 42,
                              640.0f, 192.0f, cyanAccent, sf::Color(8, 38, 72, 230),
                              easeOutCubicF((t - 0.16f) / 0.55f), slideUp);

    sf::Text subLine("2D GRAPHICS  |  ALGORITHMIC RACING CHALLENGE", ru.getMonoFont(), 13);
    subLine.setStyle(sf::Text::Bold);
    sf::FloatRect sb = subLine.getLocalBounds();
    subLine.setOrigin(sb.left + sb.width * 0.5f, sb.top + sb.height * 0.5f);
    subLine.setPosition(640.0f, 244.0f + slideUp * 0.5f);
    subLine.setFillColor(withAlpha(sf::Color(198, 218, 240), easeOutCubicF((t - 0.24f) / 0.50f)));
    target.draw(subLine);

    drawExpandingRule(target, 640.0f, 274.0f, 480.0f, 2.0f, cyanAccent, (t - 0.20f) / 0.55f);

    // 3. Creators Showcase Centered Strictly Inside the Track Corridor Above the Checkered Line
    //    (Track corridor spans Y ~ 315..488 cleanly inside both white converging side rails)
    const float credVis = easeOutCubicF((t - 0.30f) / 0.45f);
    if (credVis > 0.01f) {
        drawCenteredArcadeHeading(target, ru.getArcadeFont(), "DEVELOPED BY", 18,
                                  640.0f, 316.0f, goldAccent, sf::Color(95, 50, 5, 220), credVis);

        // Matching crisp flanking hairline rules cleanly left & right of DEVELOPED BY
        const float pinW = 68.0f * easeInOutCubicF((t - 0.34f) / 0.45f);
        sf::RectangleShape pinL(sf::Vector2f(pinW, 1.5f));
        pinL.setPosition(552.0f - pinW, 315.5f);
        pinL.setFillColor(withAlpha(goldAccent, 0.72f * credVis));
        target.draw(pinL);

        sf::RectangleShape pinR(sf::Vector2f(pinW, 1.5f));
        pinR.setPosition(728.0f, 315.5f);
        pinR.setFillColor(withAlpha(goldAccent, 0.72f * credVis));
        target.draw(pinR);
    }

    // Centerpiece Creator Credits in signature Arcade Classic typography inside track asphalt (Y: 356..456)
    drawTypewriterNameReveal(target, ru.getArcadeFont(), "SHAIMAN QASIR", 28,
                             640.0f, 358.0f, whiteCol, cyanAccent, animTime_, 0.38f, 0.42f, fade);
    drawTypewriterNameReveal(target, ru.getArcadeFont(), "SOHAIB AKHLAQ", 28,
                             640.0f, 398.0f, sf::Color(165, 238, 255), cyanAccent, animTime_, 0.64f, 0.42f, fade);
    drawTypewriterNameReveal(target, ru.getArcadeFont(), "MUHAMMAD HASSAM", 28,
                             640.0f, 438.0f, whiteCol, goldAccent, animTime_, 0.90f, 0.44f, fade);

    // 4. Prominent Action Pill Framed Below Checkered Start/Finish Line (Y: 632..680)
    drawSpacePrompt(target, "PRESS SPACE TO START", cyanAccent, (t - 0.55f) / 0.55f);
}

} // namespace src
