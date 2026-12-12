#pragma once

#include "CityDots.h"
#include "SpreadEvent.h"
#include "SpreadPulses.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <filesystem>

class Simulation;

// Everything that makes the spread visible on the map: the dots on hacked cities
// and the pulses that travel along cables and flights when the hack jumps.
//
// It watches the simulation's event list, so the simulation never needs to know
// anything about drawing.
class SpreadView
{
public:
    bool load(const std::filesystem::path& assetsFolder);

    // Where the player clicked to release the zero-day. Call before starting the simulation.
    void setReleasePoint(sf::Vector2f releasePoint);

    void update(const Simulation& simulation, float elapsedSeconds);
    void draw(sf::RenderTarget& target, const Simulation& simulation, const MapScale& scale) const;

private:
    void showEvent(const SpreadEvent& event);

    sf::Texture glow_;
    CityDots dots_;
    SpreadPulses pulses_;
    sf::Vector2f releasePoint_;
    std::size_t shownEventCount_ = 0;
    float animationSeconds_ = 0.f;
};
