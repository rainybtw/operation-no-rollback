#pragma once

#include <cmath>

// How the map is currently shown on screen. Dots and glows are sized in screen
// pixels, so they stay readable at any zoom instead of shrinking with the map.
struct MapScale
{
    float worldUnitsPerPixel = 1.f;   // how much of the map one screen pixel covers
    float dotGrowth = 1.f;            // dots grow a little as the player zooms in
};

// Dots grow with the square root of the zoom: noticeable up close, but never huge.
inline MapScale makeMapScale(float worldUnitsPerPixel, float zoom)
{
    constexpr float kGrowthExponent = 0.5f;
    return MapScale{ worldUnitsPerPixel, std::pow(zoom, kGrowthExponent) };
}
