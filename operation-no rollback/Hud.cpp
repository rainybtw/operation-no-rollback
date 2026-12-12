#include "Hud.h"

#include "GameClock.h"
#include "Simulation.h"
#include "SpreadEvent.h"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace
{
    constexpr unsigned kTextSize = 20;
    constexpr float kBarHeight = 44.f;
    constexpr float kPadding = 16.f;
    constexpr float kTextOffsetInBar = 10.f;
    constexpr float kTopTextY = 12.f;
    constexpr std::size_t kFeedLineCount = 4;
    constexpr float kFeedTopY = 44.f;
    constexpr float kFeedLineHeight = 26.f;
    constexpr float kOldestFeedBrightness = 0.45f;

    const sf::Color kBarColor(10, 16, 28, 230);
    const sf::Color kBarEdgeColor(40, 60, 90);
    const sf::Color kTextColor(223, 233, 245);
    const sf::Color kDimTextColor(130, 150, 175);

    std::string withThousandsSeparators(long long value)
    {
        std::string digits = std::to_string(value);
        for (int position = static_cast<int>(digits.size()) - 3; position > 0; position -= 3)
        {
            digits.insert(static_cast<std::size_t>(position), ",");
        }

        return digits;
    }

    std::string describeEvent(const SpreadEvent& event)
    {
        const std::string day = "Day " + std::to_string(event.day) + "  ";
        const std::string destination(continentName(event.to));
        if (event.from == Continent::None)
        {
            return day + "Zero-day released in " + destination;
        }

        return day + "Reached " + destination + " from " + std::string(continentName(event.from))
            + " " + std::string(mediumPhrase(event.medium));
    }

    std::string speedText(GameSpeed speed)
    {
        if (speed == GameSpeed::Paused)
        {
            return "PAUSED";
        }

        return "SPEED " + std::to_string(speedMultiplier(speed)) + "x";
    }
}

Hud::Hud(const sf::Font& font)
    : text_(font, "", kTextSize)
{
}

void Hud::draw(sf::RenderTarget& target, const Simulation& simulation, const GameClock& clock, Continent hovered)
{
    drawBar(target);
    drawStats(target, simulation, clock);
    drawHoveredContinent(target, hovered);
    drawHint(target, simulation);
    drawEventFeed(target, simulation);
}

void Hud::drawBar(sf::RenderTarget& target)
{
    const sf::Vector2f windowSize(target.getSize());
    const float barTop = windowSize.y - kBarHeight;

    sf::RectangleShape bar(sf::Vector2f(windowSize.x, kBarHeight));
    bar.setPosition(sf::Vector2f(0.f, barTop));
    bar.setFillColor(kBarColor);
    target.draw(bar);

    sf::RectangleShape edge(sf::Vector2f(windowSize.x, 1.f));
    edge.setPosition(sf::Vector2f(0.f, barTop));
    edge.setFillColor(kBarEdgeColor);
    target.draw(edge);
}

void Hud::drawStats(sf::RenderTarget& target, const Simulation& simulation, const GameClock& clock)
{
    const sf::Vector2f windowSize(target.getSize());
    const float textY = windowSize.y - kBarHeight + kTextOffsetInBar;

    const std::string stats = "DAY " + std::to_string(simulation.day())
        + "    DATA " + withThousandsSeparators(static_cast<long long>(simulation.data()))
        + "    WORLD " + std::to_string(static_cast<int>(simulation.worldHackedFraction() * 100.0)) + "%";
    drawTextAt(target, stats, sf::Vector2f(kPadding, textY), kTextColor);

    drawTextRightAligned(target, speedText(clock.speed()) + "    [Space] pause  [1 2 3] speed",
                         windowSize.x - kPadding, textY, kDimTextColor);
}

void Hud::drawHoveredContinent(sf::RenderTarget& target, Continent hovered)
{
    drawTextAt(target, std::string(continentName(hovered)), sf::Vector2f(kPadding, kTopTextY), kTextColor);
}

void Hud::drawHint(sf::RenderTarget& target, const Simulation& simulation)
{
    if (simulation.isWorldHacked())
    {
        drawTextCentered(target, "Every continent is hacked. Endings arrive in a later milestone.", kTopTextY, kTextColor);
    }
    else if (!simulation.hasStarted())
    {
        drawTextCentered(target, "Click a continent to release the zero-day", kTopTextY, kTextColor);
    }
}

void Hud::drawEventFeed(sf::RenderTarget& target, const Simulation& simulation)
{
    const std::vector<SpreadEvent>& events = simulation.events();
    const std::size_t shownCount = std::min(events.size(), kFeedLineCount);
    const std::size_t firstShown = events.size() - shownCount;

    for (std::size_t line = 0; line < shownCount; ++line)
    {
        // Older lines fade, so the newest event stands out.
        const float age = shownCount > 1 ? static_cast<float>(line) / static_cast<float>(shownCount - 1) : 1.f;
        const float brightness = kOldestFeedBrightness + (1.f - kOldestFeedBrightness) * age;
        const sf::Color color(static_cast<std::uint8_t>(kTextColor.r * brightness),
                              static_cast<std::uint8_t>(kTextColor.g * brightness),
                              static_cast<std::uint8_t>(kTextColor.b * brightness));

        const sf::Vector2f position(kPadding, kFeedTopY + kFeedLineHeight * static_cast<float>(line));
        drawTextAt(target, describeEvent(events[firstShown + line]), position, color);
    }
}

void Hud::drawTextAt(sf::RenderTarget& target, const std::string& text, sf::Vector2f position, sf::Color color)
{
    text_.setString(text);
    text_.setFillColor(color);
    text_.setPosition(position);
    target.draw(text_);
}

void Hud::drawTextRightAligned(sf::RenderTarget& target, const std::string& text, float rightEdge, float y, sf::Color color)
{
    text_.setString(text);
    const float width = text_.getLocalBounds().size.x;
    drawTextAt(target, text, sf::Vector2f(rightEdge - width, y), color);
}

void Hud::drawTextCentered(sf::RenderTarget& target, const std::string& text, float y, sf::Color color)
{
    text_.setString(text);
    const float width = text_.getLocalBounds().size.x;
    const float windowWidth = static_cast<float>(target.getSize().x);
    drawTextAt(target, text, sf::Vector2f((windowWidth - width) / 2.f, y), color);
}
