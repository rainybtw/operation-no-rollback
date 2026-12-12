#include "SpreadPulses.h"

#include "Csv.h"
#include "Glow.h"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

namespace
{
    constexpr float kPulseSeconds = 2.5f;
    constexpr float kTrailShare = 0.35f;         // how much of the route behind the head stays lit
    constexpr float kHeadRadiusPixels = 12.f;
    constexpr float kHeadHaloRadiusPixels = 26.f;

    const sf::Color kTrailColor(255, 70, 50);
    const sf::Color kHeadColor(255, 220, 200);
    const sf::Color kHeadHaloColor(255, 60, 40, 90);

    float distanceBetween(sf::Vector2f first, sf::Vector2f second)
    {
        return std::hypot(second.x - first.x, second.y - first.y);
    }

    float routeLength(const std::vector<std::vector<sf::Vector2f>>& route)
    {
        float length = 0.f;
        for (const auto& polyline : route)
        {
            for (std::size_t i = 1; i < polyline.size(); ++i)
            {
                length += distanceBetween(polyline[i - 1], polyline[i]);
            }
        }

        return length;
    }

    sf::Vector2f pointAlongRoute(const std::vector<std::vector<sf::Vector2f>>& route, float distance)
    {
        sf::Vector2f lastPoint;
        for (const auto& polyline : route)
        {
            for (std::size_t i = 1; i < polyline.size(); ++i)
            {
                const float segmentLength = distanceBetween(polyline[i - 1], polyline[i]);
                lastPoint = polyline[i];
                if (distance <= segmentLength)
                {
                    const float share = segmentLength > 0.f ? distance / segmentLength : 0.f;
                    return polyline[i - 1] + (polyline[i] - polyline[i - 1]) * share;
                }

                distance -= segmentLength;
            }
        }

        return lastPoint;
    }

    // Adds the part of the route between two distances as lines that fade in toward the head.
    void appendTrail(sf::VertexArray& lines, const std::vector<std::vector<sf::Vector2f>>& route,
                     float trailStart, float trailEnd)
    {
        float travelled = 0.f;
        for (const auto& polyline : route)
        {
            for (std::size_t i = 1; i < polyline.size(); ++i)
            {
                const float segmentEnd = travelled + distanceBetween(polyline[i - 1], polyline[i]);
                const bool insideTrail = travelled >= trailStart && segmentEnd <= trailEnd;
                if (insideTrail)
                {
                    const float brightness = (segmentEnd - trailStart) / (trailEnd - trailStart);
                    const sf::Color color(kTrailColor.r, kTrailColor.g, kTrailColor.b,
                                          static_cast<std::uint8_t>(255.f * brightness * brightness));
                    lines.append(sf::Vertex{ polyline[i - 1], color, sf::Vector2f() });
                    lines.append(sf::Vertex{ polyline[i], color, sf::Vector2f() });
                }

                travelled = segmentEnd;
            }
        }
    }
}

bool SpreadPulses::load(const std::filesystem::path& pathsFile)
{
    std::vector<CsvRow> rows;
    if (!readCsvRows(pathsFile, rows))
    {
        std::cerr << "Could not open " << pathsFile.string() << "\n";
        return false;
    }

    for (const CsvRow& row : rows)
    {
        const bool isComplete = row.size() >= 6;
        if (!isComplete)
        {
            continue;
        }

        const Continent from = static_cast<Continent>(std::stoi(row[0]));
        const Continent to = static_cast<Continent>(std::stoi(row[1]));
        const std::size_t segment = static_cast<std::size_t>(std::stoi(row[3]));
        const sf::Vector2f point(std::stof(row[4]), std::stof(row[5]));

        auto stored = std::find_if(storedRoutes_.begin(), storedRoutes_.end(),
                                   [&](const StoredRoute& candidate) { return candidate.from == from && candidate.to == to; });
        if (stored == storedRoutes_.end())
        {
            storedRoutes_.push_back({ from, to, {} });
            stored = storedRoutes_.end() - 1;
        }

        while (stored->route.size() <= segment)
        {
            stored->route.emplace_back();
        }

        stored->route[segment].push_back(point);
    }

    return true;
}

sf::Vector2f SpreadPulses::arrivalPoint(Continent from, Continent to) const
{
    const Route route = routeBetween(from, to);
    if (route.empty() || route.back().empty())
    {
        std::cerr << "No route stored between continents " << static_cast<int>(from) << " and " << static_cast<int>(to) << "\n";
        return sf::Vector2f();
    }

    return route.back().back();
}

void SpreadPulses::spawn(Continent from, Continent to)
{
    Pulse pulse;
    pulse.route = routeBetween(from, to);
    pulses_.push_back(pulse);
}

void SpreadPulses::update(float elapsedSeconds)
{
    for (Pulse& pulse : pulses_)
    {
        pulse.elapsedSeconds += elapsedSeconds;
    }

    pulses_.erase(std::remove_if(pulses_.begin(), pulses_.end(),
                                 [](const Pulse& pulse) { return pulse.elapsedSeconds >= kPulseSeconds; }),
                  pulses_.end());
}

void SpreadPulses::draw(sf::RenderTarget& target, const sf::Texture& glow, const MapScale& scale) const
{
    sf::VertexArray trails(sf::PrimitiveType::Lines);
    sf::VertexArray heads(sf::PrimitiveType::Triangles);

    for (const Pulse& pulse : pulses_)
    {
        const float totalLength = routeLength(pulse.route);
        const float progress = std::min(pulse.elapsedSeconds / kPulseSeconds, 1.f);
        const float headDistance = totalLength * progress;
        const float trailStart = std::max(0.f, headDistance - totalLength * kTrailShare);

        appendTrail(trails, pulse.route, trailStart, headDistance);

        const sf::Vector2f head = pointAlongRoute(pulse.route, headDistance);
        const float worldUnitsPerDotPixel = scale.worldUnitsPerPixel * scale.dotGrowth;
        appendGlowQuad(heads, glow, head, kHeadHaloRadiusPixels * worldUnitsPerDotPixel, kHeadHaloColor);
        appendGlowQuad(heads, glow, head, kHeadRadiusPixels * worldUnitsPerDotPixel, kHeadColor);
    }

    sf::RenderStates additive;
    additive.blendMode = sf::BlendAdd;
    target.draw(trails, additive);

    additive.texture = &glow;
    target.draw(heads, additive);
}

// The route as travelled from `from` to `to`. Routes are stored once, so the other direction is the reverse.
SpreadPulses::Route SpreadPulses::routeBetween(Continent from, Continent to) const
{
    for (const StoredRoute& stored : storedRoutes_)
    {
        if (stored.from == from && stored.to == to)
        {
            return stored.route;
        }

        if (stored.from == to && stored.to == from)
        {
            Route reversed = stored.route;
            std::reverse(reversed.begin(), reversed.end());
            for (Polyline& polyline : reversed)
            {
                std::reverse(polyline.begin(), polyline.end());
            }

            return reversed;
        }
    }

    return Route();
}
