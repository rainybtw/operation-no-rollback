#pragma once

#include "Continent.h"
#include "MapScale.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <array>
#include <filesystem>
#include <random>
#include <vector>

class Simulation;

// Draws every city as a light: cool white while untouched, red once hacked.
//
// The simulation only knows what share of a continent is hacked. This layer turns
// that share into red lights: cities turn red one after another, starting where the
// hack entered the continent and favoring big cities, until the red cities hold that
// share of the continent's city population.
class CityDots
{
public:
    bool load(const std::filesystem::path& citiesFile);

    // Decides where the hack enters a continent. Cities turn red outward from this point.
    void setEntryPoint(Continent continent, sf::Vector2f entryPoint);

    void draw(sf::RenderTarget& target, const sf::Texture& glow, const Simulation& simulation,
              const MapScale& scale, float animationSeconds) const;

private:
    struct City
    {
        sf::Vector2f position;
        double population = 0.0;
    };

    struct ContinentCities
    {
        std::vector<City> cities;
        std::vector<std::size_t> hackingOrder;   // indexes into cities, first to turn red first
        double totalPopulation = 0.0;
    };

    std::vector<bool> hackedCities(const ContinentCities& continent, double hackedFraction) const;

    std::array<ContinentCities, kContinentCount> continents_;
    std::mt19937 random_{ 12345 };   // only shuffles the order cities turn red in, never the game rules
};
