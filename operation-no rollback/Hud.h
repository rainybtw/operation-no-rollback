#pragma once

#include "Continent.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>

#include <string>

class GameClock;
class Simulation;

// The always-visible interface: a bar along the bottom with the day, Data, how
// much of the world is hacked and the game speed, plus the hovered continent
// and a hint at the top. It only reads the game, it never changes it.
class Hud
{
public:
    explicit Hud(const sf::Font& font);

    void draw(sf::RenderTarget& target, const Simulation& simulation, const GameClock& clock, Continent hovered);

private:
    void drawBar(sf::RenderTarget& target);
    void drawStats(sf::RenderTarget& target, const Simulation& simulation, const GameClock& clock);
    void drawHoveredContinent(sf::RenderTarget& target, Continent hovered);
    void drawHint(sf::RenderTarget& target, const Simulation& simulation);
    void drawEventFeed(sf::RenderTarget& target, const Simulation& simulation);

    void drawTextAt(sf::RenderTarget& target, const std::string& text, sf::Vector2f position, sf::Color color);
    void drawTextRightAligned(sf::RenderTarget& target, const std::string& text, float rightEdge, float y, sf::Color color);
    void drawTextCentered(sf::RenderTarget& target, const std::string& text, float y, sf::Color color);

    sf::Text text_;
};
