#pragma once

#include "Continent.h"
#include "MapScale.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <filesystem>
#include <vector>

// The glowing signal that travels along a cable or flight route whenever the
// hack jumps to another continent, so the player can see how it got there.
class SpreadPulses
{
public:
    bool load(const std::filesystem::path& pathsFile);

    // Where the hack arrives on `to` when it comes from `from`: the hub city at the end of the route.
    sf::Vector2f arrivalPoint(Continent from, Continent to) const;

    void spawn(Continent from, Continent to);
    void update(float elapsedSeconds);
    void draw(sf::RenderTarget& target, const sf::Texture& glow, const MapScale& scale) const;

private:
    // A route is one or more polylines. It has several only when it crosses the edge of the map.
    using Polyline = std::vector<sf::Vector2f>;
    using Route = std::vector<Polyline>;

    struct StoredRoute
    {
        Continent from;
        Continent to;
        Route route;
    };

    struct Pulse
    {
        Route route;
        float elapsedSeconds = 0.f;
    };

    Route routeBetween(Continent from, Continent to) const;

    std::vector<StoredRoute> storedRoutes_;
    std::vector<Pulse> pulses_;
};
