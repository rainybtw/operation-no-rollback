#include "CityDots.h"

#include "Csv.h"
#include "Glow.h"
#include "Simulation.h"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <utility>

namespace
{
    // How strongly big cities turn red before small ones. 0 = only distance matters.
    constexpr double kPopulationPull = 0.3;
    constexpr double kMinimumDistance = 20.0;   // map pixels, so a city right at the entry point still sorts sensibly
    constexpr double kLowestJitter = 0.8;
    constexpr double kHighestJitter = 1.25;

    // Bigger cities get bigger lights. Sizes below are in screen pixels, multiplied by this scale.
    constexpr double kReferencePopulation = 100000.0;
    constexpr float kSmallestCityScale = 0.5f;
    constexpr float kLargestCityScale = 1.8f;

    constexpr float kUntouchedGlowRadiusPixels = 6.f;
    constexpr float kUntouchedCoreRadiusPixels = 1.8f;
    constexpr float kUntouchedGlowAlpha = 60.f;
    const sf::Color kUntouchedGlowColor(111, 168, 255);
    const sf::Color kUntouchedCoreColor(230, 238, 251);

    constexpr float kHackedGlowRadiusPixels = 10.f;
    constexpr float kHackedCoreRadiusPixels = 3.f;
    constexpr float kHackedGlowAlpha = 110.f;
    constexpr float kBreathsPerSecond = 2.5f;
    const sf::Color kHackedGlowColor(255, 60, 40);
    const sf::Color kHackedCoreColor(255, 200, 180);

    float cityScale(double population)
    {
        const float scale = kSmallestCityScale + 0.5f * static_cast<float>(std::log10(population / kReferencePopulation));
        return std::clamp(scale, kSmallestCityScale, kLargestCityScale);
    }

    sf::Color withAlpha(sf::Color color, float alpha)
    {
        return sf::Color(color.r, color.g, color.b, static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 255.f)));
    }

    void appendUntouchedCity(sf::VertexArray& glows, sf::VertexArray& cores, const sf::Texture& glow,
                             sf::Vector2f position, double population, const MapScale& scale)
    {
        const float worldUnitsPerPixel = scale.worldUnitsPerPixel * scale.dotGrowth * cityScale(population);
        appendGlowQuad(glows, glow, position, kUntouchedGlowRadiusPixels * worldUnitsPerPixel,
                       withAlpha(kUntouchedGlowColor, kUntouchedGlowAlpha));
        appendGlowQuad(cores, glow, position, kUntouchedCoreRadiusPixels * worldUnitsPerPixel, kUntouchedCoreColor);
    }

    void appendHackedCity(sf::VertexArray& glows, sf::VertexArray& cores, const sf::Texture& glow,
                          sf::Vector2f position, double population, const MapScale& scale, float animationSeconds)
    {
        const float worldUnitsPerPixel = scale.worldUnitsPerPixel * scale.dotGrowth * cityScale(population);

        // Each city breathes a little out of step with its neighbors, so the dots feel alive.
        const float breathing = 0.75f + 0.25f * std::sin(animationSeconds * kBreathsPerSecond + position.x * 0.013f);
        appendGlowQuad(glows, glow, position, kHackedGlowRadiusPixels * worldUnitsPerPixel,
                       withAlpha(kHackedGlowColor, kHackedGlowAlpha * breathing));
        appendGlowQuad(cores, glow, position, kHackedCoreRadiusPixels * worldUnitsPerPixel, kHackedCoreColor);
    }
}

bool CityDots::load(const std::filesystem::path& citiesFile)
{
    std::vector<CsvRow> rows;
    if (!readCsvRows(citiesFile, rows))
    {
        std::cerr << "Could not open " << citiesFile.string() << "\n";
        return false;
    }

    for (const CsvRow& row : rows)
    {
        const bool isComplete = row.size() >= 4;
        if (!isComplete)
        {
            continue;
        }

        const int continentId = std::stoi(row[3]);
        const bool isRealContinent = continentId >= 1 && continentId <= static_cast<int>(kContinentCount);
        if (!isRealContinent)
        {
            continue;
        }

        ContinentCities& continent = continents_[continentIndex(static_cast<Continent>(continentId))];
        const double population = std::stod(row[2]);
        continent.cities.push_back({ sf::Vector2f(std::stof(row[0]), std::stof(row[1])), population });
        continent.totalPopulation += population;
    }

    return true;
}

void CityDots::setEntryPoint(Continent continent, sf::Vector2f entryPoint)
{
    ContinentCities& target = continents_[continentIndex(continent)];

    // Lower score turns red earlier: close to the entry point and big.
    std::vector<std::pair<double, std::size_t>> scoredCities;
    for (std::size_t index = 0; index < target.cities.size(); ++index)
    {
        const City& city = target.cities[index];
        const double distance = std::hypot(city.position.x - entryPoint.x, city.position.y - entryPoint.y);
        const double jitter = std::uniform_real_distribution<double>(kLowestJitter, kHighestJitter)(random_);
        const double score = (distance + kMinimumDistance) * jitter / std::pow(city.population, kPopulationPull);
        scoredCities.push_back({ score, index });
    }

    std::sort(scoredCities.begin(), scoredCities.end());

    target.hackingOrder.clear();
    for (const auto& scoredCity : scoredCities)
    {
        target.hackingOrder.push_back(scoredCity.second);
    }
}

void CityDots::draw(sf::RenderTarget& target, const sf::Texture& glow, const Simulation& simulation,
                    const MapScale& scale, float animationSeconds) const
{
    sf::VertexArray untouchedGlows(sf::PrimitiveType::Triangles);
    sf::VertexArray untouchedCores(sf::PrimitiveType::Triangles);
    sf::VertexArray hackedGlows(sf::PrimitiveType::Triangles);
    sf::VertexArray hackedCores(sf::PrimitiveType::Triangles);

    for (const Continent continent : kAllContinents)
    {
        const ContinentCities& cities = continents_[continentIndex(continent)];
        const std::vector<bool> isHacked = hackedCities(cities, simulation.hackedFraction(continent));

        for (std::size_t index = 0; index < cities.cities.size(); ++index)
        {
            const City& city = cities.cities[index];
            if (isHacked[index])
            {
                appendHackedCity(hackedGlows, hackedCores, glow, city.position, city.population, scale, animationSeconds);
            }
            else
            {
                appendUntouchedCity(untouchedGlows, untouchedCores, glow, city.position, city.population, scale);
            }
        }
    }

    sf::RenderStates additive;
    additive.texture = &glow;
    additive.blendMode = sf::BlendAdd;

    // Hacked lights are drawn last, so they sit on top of the white ones.
    target.draw(untouchedGlows, additive);
    target.draw(untouchedCores, additive);
    target.draw(hackedGlows, additive);
    target.draw(hackedCores, additive);
}

// Marks the first cities in hacking order, until together they hold the hacked share of the
// continent's city population. At least one city is marked as soon as anything is hacked.
std::vector<bool> CityDots::hackedCities(const ContinentCities& continent, double hackedFraction) const
{
    std::vector<bool> isHacked(continent.cities.size(), false);
    if (hackedFraction <= 0.0)
    {
        return isHacked;
    }

    const double populationToCover = hackedFraction * continent.totalPopulation;
    double covered = 0.0;
    for (const std::size_t index : continent.hackingOrder)
    {
        const bool coveredEnough = covered >= populationToCover;
        if (coveredEnough)
        {
            break;
        }

        isHacked[index] = true;
        covered += continent.cities[index].population;
    }

    return isHacked;
}
